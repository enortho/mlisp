#include "interpreter.h"
#include "lptr.h"
#include "parser.h"
#include "primitive.h"
#include "specialform.h"
#include "overloads.h"
#include "val.h"
#include <cassert>
#include <format>
#include <memory>
#include <span>
#include <sstream>
#include <stdexcept>
#include <variant>

Interpreter::Interpreter() 
  : heap{}, 
    global_env{std::make_shared<Env>(this->heap)} {
      bind_primitives();
    }

auto Interpreter::read_in(const Expr &expr) -> Val {
  return std::visit(overloads{
      [](const NilE &) { return Val{Nil{}}; },
      [](const IntE &i) { return Val{Int{i.n}}; },
      [](const SymbolE &s) { return Val{Symbol(s.s)}; },
      [](const StringE &s) { return Val{String(s.s)}; },
    [&](const ConsE &cons) { 
      lptr allocd_car = heap.alloc(read_in(*cons.car)); // copy from the expr is okay<3
      lptr allocd_cdr = heap.alloc(read_in(*cons.cdr));      
      return Val{Cons{.car=allocd_car, .cdr=allocd_cdr}};
    }
  }, expr);
}

auto Interpreter::bind_primitives() -> void {
  for (const PrimitiveFn &primitivefn : Primitive::primitives) {
    global_env->set(Symbol{primitivefn.debug_name}, primitivefn);
  }
  global_env->set(Symbol{"nil"}, Val::nil);
  global_env->set(Symbol{"t"}, Symbol{"t"});
}

auto Interpreter::val_equal(const Val &v1, const Val &v2) -> bool {
  // regular == should work as needed for non-cons values
  // for cons values chase the references
  return v1 == v2 || std::visit(overloads {
    [&](const Cons &c1) {
      if (const Cons *c2 = std::get_if<Cons>(&v2)) {
        bool cars_equal = val_equal(heap.deref(c1.car), heap.deref(c2->car));
        if (!cars_equal) return false;
        return val_equal(heap.deref(c1.cdr), heap.deref(c2->cdr));
      }
      return false;
    },
    [&](const auto &) { return false; },
  }, v1);
}

auto Interpreter::eval(Val &val, const std::shared_ptr<Env> &env) -> Val {
  if (auto *symbol = std::get_if<Symbol>(&val)) {
    lptr ref = env->lookup_ref(*symbol);
    if (ref == lptr::null) throw std::runtime_error(std::format("{} is unbound", symbol->s));
    return heap.deref(ref);
  }
  
  auto maybe_special_form_result = handle_special_forms(val, env);
  if (maybe_special_form_result.has_value()) {
    return maybe_special_form_result.value();
  }

  if (const auto *cons = std::get_if<Cons>(&val)) {
    if (!is_proper_list(val)) throw std::runtime_error("Form must be a proper list");
    // (<closure> arg1 arg2 arg3)
    auto &car = heap.deref(cons->car);
    auto should_be_callable = eval(car, env);
    if (const auto *closure = std::get_if<Closure>(&should_be_callable)) {
      int remaining = closure->arity();
      int list_arg_index = 1;  // arg1
      int param_index = 0;
      // evaluate + bind the args
      while (remaining > 0) {
        auto maybe_arg = get_nth(val, list_arg_index);
        if (!maybe_arg.has_value()) throw std::runtime_error(std::format("Function has arity {}, called with {} args instead", closure->arity(), list_arg_index));
        auto arg = std::move(maybe_arg.value());
        const auto &&evald_arg = eval(arg, env);
        const auto &symbol_to_bind_to = closure->parameters.at(param_index);
        closure->env->push(symbol_to_bind_to, evald_arg);
        --remaining;
        ++list_arg_index;
        ++param_index;
      }

      // now call the closure!
      return eval(heap.deref(closure->body), closure->env);
    } else if (const Macro *macro = std::get_if<Macro>(&should_be_callable)) {
      if (!is_proper_list(val)) throw std::runtime_error("Form must be a proper list");
      // don't evaluate the args before passing into the macro, but do eval what comes out after calling it! a backwards function yipee
      int remaining = macro->arity();
      int list_arg_index = 1; // start at arg1 like in lambda
      int param_index = 0;  // index for the parameters in the macro
      while (remaining > 0) {
        auto maybe_arg = get_nth(val, list_arg_index);
        if (!maybe_arg.has_value()) throw std::runtime_error(std::format("Macro has arity {}, called with {} args instead", macro->arity(), list_arg_index));
        Val &arg = std::move(maybe_arg.value());

        const Symbol &symbol_to_bind_to = macro->parameters.at(param_index);
        macro->env->push(symbol_to_bind_to, arg);

        --remaining;
        ++list_arg_index;
        ++param_index;
      }
      Val code_to_eval = eval(heap.deref(macro->body), macro->env);
      return eval(code_to_eval, env);
    }
    else if (const PrimitiveFn *primitivefn = std::get_if<PrimitiveFn>(&should_be_callable)) {
      // gather the remaining things into a span (vector)
      // (<pfn> arg1 arg2 ...)
      auto unevald_argv = vector_from_cons(heap.deref(cons->cdr), heap);
      std::vector<Val> argv;
      for (auto &val : unevald_argv) {
        argv.push_back(eval(val, env));
      }
      return primitivefn->handler(argv, *env);
    }
    throw std::runtime_error(std::format("{} is not a function", should_be_callable.show()));
  }

  return val;
}

auto Interpreter::eval(const Expr &expr) -> Val {
  Val evald = read_in(expr);
  return eval(evald, global_env);
}

auto Interpreter::handle_special_forms(Val &v, const std::shared_ptr<Env> &env) -> std::optional<Val> {
  if (const auto *cons = std::get_if<Cons>(&v)) {
    const Val &should_be_symbol = heap.deref(cons->car);
    if (const Symbol *name = std::get_if<Symbol>(&should_be_symbol)) {
      const Val &special_form_args = heap.deref(cons->cdr);
      const std::vector<Val> args_as_vector = vector_from_cons(special_form_args, heap);
      const std::span<const Val> args_as_span = std::span(args_as_vector);
      for (const SpecialForm &special_form : SpecialForms::All) {
        if (special_form.matches(*name)) {
          return special_form.transform(args_as_span, env, [this,env](Val v) { return this->eval(v, env); });
        }
      }

    }
  }
  
  return std::nullopt;
}

auto Interpreter::get_nth(Val &v, int n) -> std::optional<std::reference_wrapper<Val>> {
  assert(n >= 0);
  Val thing = v;
  while (auto *cons = std::get_if<Cons>(&thing)) {
    if (n == 0) {
      auto &car = heap.deref(cons->car);
      return std::ref(car);
    }
    thing = heap.deref(cons->cdr);
    --n;
  }
  return {};
}

auto Interpreter::is_proper_list(const Val &v) -> bool {
  return std::visit(overloads {
    [](const Nil &) { return true; },
    [&](const Cons &cons) { return is_proper_list(heap.deref(cons.cdr)); },
    [](const auto &) { return false; },
  }, v);
}

auto Interpreter::run_repl(std::istream &in, std::ostream &out, std::ostream &err) -> void {
  std::string line;
  std::println(out, "Welcome to MLisp! Enter forms below to evaluate them, or enter (quit) to exit:");
  auto quit_expr = exprlist(SymbolE{"quit"});
  while (true) {
    gc();
    if (show_memory_diagnostics) {
      std::println(out, "DEBUG: {}", heap.display_memory_usage());
    }
    std::print(out, "> ");
    std::getline(in, line);
    auto maybe_exprs = lex_parse(line);
    if (!maybe_exprs.has_value()) {
      std::println(err, "PARSE ERROR: {}", maybe_exprs.error());
      continue;
    }
    auto exprs = std::move(maybe_exprs.value());
    if (exprs.size() == 0) continue;
    Val v;

    bool stop_bc_errored = false;
    for (const auto &expr : exprs) {
      if (stop_bc_errored) break;
      if (expr == quit_expr) return;
      try {
        v = eval(expr);
        stop_bc_errored = false;
      } catch (std::runtime_error &e) {
        std::println(err, "ERROR: {}", e.what());
        stop_bc_errored = true;
      }
    }
    if (stop_bc_errored) continue;
    std::println(out, "{}", heap.pprint(v));
  }
}

auto Interpreter::interpret(std::istream &src) -> Val {
  std::ostringstream buffer;
  buffer << src.rdbuf();
  std::string src_string = buffer.str();
  auto maybe_exprs = lex_parse(src_string);
  if (!maybe_exprs.has_value()) throw std::runtime_error(maybe_exprs.error());
  auto exprs = std::move(maybe_exprs.value());
  if (exprs.size() == 0) return Val::nil;
  Val v;
  for (const auto &expr : exprs) {
    v = eval(expr);
  }
  return v;
}

auto Interpreter::gc() -> void {
  heap.mark(); // mark all as unreachable
  heap.mark_as_reachable(*global_env);
  heap.sweep();  // take all that are still unreachable and add them to the free list
}
