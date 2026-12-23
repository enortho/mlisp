#include "interpreter.h"
#include "lptr.h"
#include "primitive.h"
#include "overloads.h"
#include "stdlib_lisp.h"
#include "specialform.h"
#include "parser.h"
#include "val.h"
#include <cassert>
#include <format>
#include <memory>
#include <span>
#include <sstream>
#include <stdexcept>
#include <variant>
#include <ranges>

Interpreter::Interpreter() 
  : heap{}, 
    global_env{std::make_shared<Env>(this->heap)} {
      bind_primitives();
      load_stdlib();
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

auto Interpreter::load_stdlib() -> void {
  auto src = std_lib_src();
  auto res = lex_parse(src);
  if (!res.has_value()) throw std::runtime_error(std::format("std.lisp: {}", res.error()));

  for (const auto &expression : res.value()) {
    eval(expression);
  }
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
      // need to loop through params and stuff
      std::vector<Val> unevald_args;

      Val args = heap.deref(cons->cdr);
      while (const Cons *argcell = std::get_if<Cons>(&args)) {
        auto arg = heap.deref(argcell->car);
        unevald_args.push_back(arg);
        args = heap.deref(argcell->cdr);
      }

      assert(std::holds_alternative<Nil>(args)); // is_proper_list check above should have stopped this

      // validate that the arg count is okay
      auto arg_count = unevald_args.size();
      auto minargs = closure->base.min_params();
      auto maxargs = closure->base.max_params();
      if (arg_count < minargs) {
        throw std::runtime_error(std::format("Function requires at least {} args, received {}", minargs, arg_count));
      }
      if (maxargs.has_value() && arg_count > maxargs.value()) {
        throw std::runtime_error(std::format("Function requires at most {} args, received {}", maxargs.value(), arg_count));
      }

      // bind the args
      auto param_count = closure->base.parameters.size();

      // TODO: create another environment to bind the args so that the closures captured is not modified during subsequent calls (i think this is happening now and its just not being tested for)
      // - i think it should still be OK and pushing new bindings in should shadow the old ones
      // TODO: would love to not need to make a shared_ptr for this, since this temp env should not escape this procedure (?) and stack-allocation should be sufficient, i need to think about that more maybe if it can escape
      //std::shared_ptr<Env> temp_env = std::make_shared<Env>(heap); (dont do it yet so i can write tests that fail, fix it, then watch them pass)
      //temp_env->parent = closure->base.env;
      if (closure->base.is_variadic) {
        assert(param_count <= arg_count); // the last and extra args should be placed into a list bound do the last param
        //((lambda (a . b) ...) 1 2) -> a = 1, b = (2)

        // first handle all the non-rest args (so bind everything but the last parameter)
        for (size_t i = 0; i < param_count - 1; ++i) {
          const Symbol &name = closure->base.parameters[i];
          auto &&evald_arg = eval(unevald_args[i], env);
          closure->base.env->push(name, evald_arg);
        }

        // example:
        //.       i is  0 1 2   3 4 5
        // lambda has   a b c . v (parameters)
        // called with  4 5 6   7 8 9 (arguments)
        // up to this point, we have bound a=4,b=5,c=2
        // still need to process indices 3 to 5 in the args (param_count - 1) to (arg_count - 1)
        // - so drop the first (param_count - 2) args, and put the rest into a list (rest_list)
        auto iter = 
          unevald_args 
          | std::views::drop(param_count - 1);
        // modify unevald_args to evaluate the rest of the args!!
        // IMPORTANT: can't do this in the loop that builds the list since that iterates in reverse
        // - (we want to evaluate parameters in order)
        for (Val &unevald_arg : iter) {
          unevald_arg = eval(unevald_arg, env);
        }
        // CAREFUL:: i reused the same vector so as to not allocate now, but the name unevald_args isnt accurate after this

        // reverse so that building the list with cons is in the correct order
        lptr rest_list = heap.alloc(Val::nil);
        for (Val &arg : iter | std::views::reverse) {
          auto allocd = heap.alloc(arg);
          rest_list = heap.alloc(Cons{.car=allocd, .cdr = rest_list});
        }
        Val head = heap.deref(rest_list);

        const Symbol &name = closure->base.parameters.at(param_count - 1);
        closure->base.env->push(name, head);
        return eval(heap.deref(closure->base.body), closure->base.env);
      }
      else {
        // this should have been validated previously
        assert(param_count == arg_count);
        for (size_t i = 0; i < arg_count; ++i) {
          const Symbol &name = closure->base.parameters[i];
          auto &&evald_arg = eval(unevald_args[i], env);
          closure->base.env->push(name,  evald_arg);
        }
        return eval(heap.deref(closure->base.body), closure->base.env);
      }
    } else if (const Macro *macro = std::get_if<Macro>(&should_be_callable)) {
      if (!is_proper_list(val)) throw std::runtime_error("Form must be a proper list");
      // (<macro> arg1 arg2 arg3)

      std::vector<Val> unevald_args;
      // collect args into vector for convenience
      Val args = heap.deref(cons->cdr);
      while (const Cons *should_be_cons = std::get_if<Cons>(&args)) {
        auto &&head = heap.deref(should_be_cons->car);
        unevald_args.push_back(head);
        args = heap.deref(should_be_cons->cdr);
      }
      assert(std::holds_alternative<Nil>(args)); // is_proper_list check above should handle this
      
      // validate args
      auto arg_count = unevald_args.size();
      auto minargs = macro->base.min_params();
      auto maxargs = macro->base.max_params();

      if (arg_count < minargs) {
        throw std::runtime_error(std::format("Macro requires at least {} args, received {}", minargs, arg_count));
      }
      if (maxargs.has_value() && arg_count > maxargs.value()) {
        throw std::runtime_error(std::format("Macro requires at most {} args, received {}", maxargs.value(), arg_count));
      }

      auto param_count = macro->base.parameters.size();
      if (macro->base.is_variadic) {
        assert(param_count <= arg_count);
        // bind the all except the first parameter
        for (size_t i = 0; i < arg_count - 1; ++i) {
          const auto &name = macro->base.parameters[i];
          const auto &unevald_arg = unevald_args[i];
          macro->base.env->push(name, unevald_arg);
        }

        // for the last parameter, collect all remaining args into a list and bind the list to the last parameter
        // like in the lambda variadic case, we skip the first param_count-2 terms
        lptr rest_list = heap.alloc(Val::nil);
        for (const auto &unevald_arg : unevald_args | std::views::drop(param_count - 1) | std::views::reverse) {
          lptr val = heap.alloc(unevald_arg);
          rest_list = heap.alloc(Cons{.car = val, .cdr = rest_list});
        }
        const auto &rest_parameter_name = macro->base.parameters.at(param_count - 1);
        macro->base.env->push(rest_parameter_name, heap.deref(rest_list));
        Val code_to_run = eval(heap.deref(macro->base.body), macro->base.env);
        return eval(code_to_run, env);
      }
      else {
        assert(param_count == arg_count);
        for (size_t i = 0; const auto &unevald_arg : unevald_args) {
          const auto &name = macro->base.parameters[i];
          macro->base.env->push(name, unevald_arg);
          ++i;
        }
        // generate the code in the caputred environment
        Val code_to_run = eval(heap.deref(macro->base.body), macro->base.env);

        // evaluate the code in the caller's environment!!!
        return eval(code_to_run, env);
      }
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
