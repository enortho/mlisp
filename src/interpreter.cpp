#include "interpreter.h"
#include "lptr.h"
#include "overloads.h"
#include <cassert>
#include <format>
#include <memory>
#include <stdexcept>
#include <variant>

Interpreter::Interpreter() 
  : heap{}, 
    global_env{std::make_shared<Env>(this->heap)} {}

auto Interpreter::read_in(const Expr &expr) -> Val {
  return std::visit(overloads {
    [](const NilE &) { return Val{Nil{}}; },
    [](const IntE &i) { return Val{Int{i.n}}; },
    [](const SymbolE &s) { return Val{Symbol(s.s)}; },
    [](const StringE &s) { return Val{String(s.s)};},
    [&](const ConsE &cons) { 
      lptr allocd_car = heap.alloc(read_in(*cons.car)); // copy from the expr is okay<3
      lptr allocd_cdr = heap.alloc(read_in(*cons.cdr));
      return Val{Cons{.car=allocd_car, .cdr=allocd_cdr}};
    }
  }, expr);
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
    return env->lookup(*symbol);
  }
  
  auto maybe_special_form_result = handle_special_forms(val, env);
  if (maybe_special_form_result) {
    return maybe_special_form_result.value();
  }

  if (const auto *cons = std::get_if<Cons>(&val)) {
    if (!is_proper_list(val)) throw std::runtime_error("Form must be a proper list");
    // (<closure> arg1 arg2 arg3)
    const auto &car = heap.deref(cons->car);
    if (const auto *closure = std::get_if<Closure>(&car)) {
      int remaining = closure->arity();
      int list_arg_index = 1;  // arg1
      int param_index = 0;
      // evaluate + bind the args
      while (remaining > 0) {
        auto maybe_arg = get_nth(val, list_arg_index);
        if (!maybe_arg.has_value()) throw std::runtime_error(std::format("Function has arity {}, called with {} args only", closure->arity(), list_arg_index));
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
    }
  }

  return val;
}

auto Interpreter::eval(const Expr &expr) -> Val {
  Val evald = read_in(expr);
  return eval(evald, global_env);
}

auto Interpreter::handle_special_forms(Val &v, const std::shared_ptr<Env> &env) -> std::optional<Val> {
  if (auto maybe_sf3 = get_sf_3args(v)) {
    auto [form, arg1, arg2, arg3] = maybe_sf3.value();
      if (form.s == "if") {
        const Val &condition = eval(arg1, env);
        if (condition.is_nil()) {
          return eval(arg3, env);
        }
        else {
          return eval(arg2, env);
        }
      }
  }
  else if (auto maybe_sf2 = get_sf_2args(v)) {
    auto [form, arg1, arg2] = maybe_sf2.value();
    if (form.s == "equal") {
      const auto a1 = eval(arg1, env);
      const auto a2 = eval(arg2, env);
      if (val_equal(a1, a2)) {
        return Val{Symbol("t")};
      }
      return Val{Nil{}};
    }
    else if (form.s == "cons") {
      const Val a1 = eval(arg1, env);
      const Val a2 = eval(arg2, env);
      return Val{Cons{.car=heap.alloc(a1), .cdr=heap.alloc(a2)}};
    }
    else if (form.s == "set") {
      if (const auto *label = std::get_if<Symbol>(&arg1)) {
        auto evald_a2 = eval(arg2, env);
        env->set(*label, evald_a2);
        return evald_a2;
      }
      throw std::runtime_error("Set requires a symbol as the first argument!");
    }
  }
  else if (auto maybe_sf1 = get_sf_1args(v)) {
    auto [form, arg] = maybe_sf1.value();
    if (form.s == "quote") {
      return arg;
    }
    else if (form.s == "car") {
      Val evald = eval(arg, env);
      return std::visit(overloads {
        [&](const Cons &c) { return heap.deref(c.car); },
        [](const auto &) { return Val::nil;},
      }, evald);
    }
    else if (form.s == "cdr") {
      Val evald = eval(arg, env);
      return std::visit(overloads {
        [&](const Cons &c) { return heap.deref(c.cdr); },
        [](const auto &) { return Val::nil; },
      }, evald);
    }
  }
  
  if (const auto *holds_form = std::get_if<Cons>(&v)) {
    // handle n-ary special forms
    const auto &car = heap.deref(holds_form->car);
    if (const auto *form = std::get_if<Symbol>(&car)) {
      if (form->s == "progn") {
        auto tail = heap.deref(holds_form->cdr);
        Val evald = Val::nil;
        while (auto *next = std::get_if<Cons>(&tail)) {
          evald = eval(heap.deref(next->car), env);
          tail = heap.deref(next->cdr);
        }
        return evald;
      }
      else if (form->s == "lambda") {
        auto tail = heap.deref(holds_form->cdr);
        std::vector<Symbol> parameters;
        if (const auto *arg_list = std::get_if<Cons>(&tail)) {
          // read each car element of the arg list and expect them to be symbols
          // stop when you hit nil
          while (true) {
            auto &car = heap.deref(arg_list->car);
            if (const auto *arg = std::get_if<Symbol>(&car)) {
              parameters.push_back(*arg);
            } else {
              throw std::runtime_error("Arguments must all be symbols!");
            }
            auto cdr = heap.deref(arg_list->cdr);
            
            if (const auto *tail = std::get_if<Cons>(&cdr)) {
              arg_list = tail;
            }
            else if (const auto *_ = std::get_if<Nil>(&cdr)) {
              break;
            }
            else {
              throw std::runtime_error("Arguments must all be symbols!");
            }
          }
        }
        else if (const auto *_ = std::get_if<Nil>(&tail)) {}
        else {
          throw std::runtime_error("Args must be a list!");
        }

        // now we have parameters built

        // capture the body as well! (pretend it only has 1 form)
        const auto maybe_body = get_nth(v, 2);
        if (!maybe_body.has_value()) throw std::runtime_error("No body!");
        const Val &body = maybe_body.value().get();
        lptr body_ptr = heap.alloc(body);
        
        // capture the environment
        std::shared_ptr<Env> new_env = std::make_shared<Env>(heap);
        new_env->parent = env;

        return Val{Closure{ 
          .env = new_env, 
          .parameters = std::move(parameters), 
          .body = body_ptr
        }};
      }
    }
  }
  return {};
}


auto Interpreter::get_sf_1args(Val &v) -> std::optional<std::tuple<Symbol&, Val&>> {
  if (auto *cons1 = std::get_if<Cons>(&v)) {
    auto &car = heap.deref(cons1->car);
    if (auto *form_symbol = std::get_if<Symbol>(&car)) {
      auto &cdr = heap.deref(cons1->cdr);
      if (auto *cons2 = std::get_if<Cons>(&cdr)) {
        auto &cddr = heap.deref(cons2->cdr);
        if (std::holds_alternative<Nil>(cddr)) {
          auto &cadr = heap.deref(cons2->car);
          return {{*form_symbol, cadr}};
        }
      }
    }
  }
  return {};
}

auto Interpreter::get_sf_2args(Val &v) -> std::optional<std::tuple<Symbol&, Val&, Val&>> {
  if (auto *cons1 = std::get_if<Cons>(&v)) {
    auto &car = heap.deref(cons1->car);
    if (auto *form_symbol = std::get_if<Symbol>(&car)) {
      auto &cdr = heap.deref(cons1->cdr);
      if (auto *cons2 = std::get_if<Cons>(&cdr)) {
        auto &cddr = heap.deref(cons2->cdr);
        if (auto *cons3 = std::get_if<Cons>(&cddr)) {
          auto &cdddr = heap.deref(cons3->cdr);
          if (std::holds_alternative<Nil>(cdddr)) {
            return {{*form_symbol, heap.deref(cons2->car), heap.deref(cons3->car)}};
          }
        }
      }
    }
  }
  return {};
}

auto Interpreter::get_sf_3args(Val &v) -> std::optional<std::tuple<Symbol&, Val&, Val&, Val&>> {
  if (auto *cons1 = std::get_if<Cons>(&v)) {
    auto &car = heap.deref(cons1->car);
    if (auto *form_symbol = std::get_if<Symbol>(&car)) {
      auto &cdr = heap.deref(cons1->cdr);
      if (auto *cons2 = std::get_if<Cons>(&cdr)) {
        auto &cddr = heap.deref(cons2->cdr);
        if (auto *cons3 = std::get_if<Cons>(&cddr)) {
          auto &cdddr = heap.deref(cons3->cdr);
          if (auto *cons4 = std::get_if<Cons>(&cdddr)) {
            auto &cddddr = heap.deref(cons4->cdr);
            if (std::holds_alternative<Nil>(cddddr)) {
            return {{*form_symbol, heap.deref(cons2->car), heap.deref(cons3->car), heap.deref(cons4->car)}};
          }
          }
        }
      }
    }
  }
  return {};
}


auto Interpreter::get_nth(Val &v, int n) -> std::optional<std::reference_wrapper<Val>> {
  assert(n >= 0);
  Val thing = v;
  if (auto *cons = std::get_if<Cons>(&v)) {
    if (n == 0) {
      auto &car = heap.deref(cons->car);
      return {std::ref(car)};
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