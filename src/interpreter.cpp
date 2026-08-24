#include "interpreter.h"
#include "lptr.h"
#include "overloads.h"
#include <cassert>
#include <stdexcept>
#include <variant>

Interpreter::Interpreter() : heap{}, env{this->heap} {

}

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

auto Interpreter::eval(Val &val) -> Val {
  if (auto *symbol = std::get_if<Symbol>(&val)) {
    return env.lookup(*symbol);
  }
  auto maybe_special_form_result = handle_special_forms(val);
  if (maybe_special_form_result) {
    return maybe_special_form_result.value();
  }

  return val;
}

auto Interpreter::eval(const Expr &expr) -> Val {
  Val &&unevald = read_in(expr);
  return eval(unevald);
}

auto Interpreter::handle_special_forms(Val &v) -> std::optional<Val> {
  if (auto maybe_sf3 = get_sf_3args(v)) {
    auto [form, arg1, arg2, arg3] = maybe_sf3.value();
      if (form.s == "if") {
        const Val &condition = eval(arg1);
        if (condition.is_nil()) {
          return eval(arg3);
        }
        else {
          return eval(arg2);
        }
      }
  }
  else if (auto maybe_sf2 = get_sf_2args(v)) {
    auto [form, arg1, arg2] = maybe_sf2.value();
    if (form.s == "equal") {
      const auto a1 = eval(arg1);
      const auto a2 = eval(arg2);
      if (val_equal(a1, a2)) {
        return Val{Symbol("t")};
      }
      return Val{Nil{}};
    }
    else if (form.s == "cons") {
      const Val a1 = eval(arg1);
      const Val a2 = eval(arg2);
      return Val{Cons{.car=heap.alloc(a1), .cdr=heap.alloc(a2)}};
    }
    else if (form.s == "set") {
      if (const auto *label = std::get_if<Symbol>(&arg1)) {
        auto evald_a2 = eval(arg2);
        env.set(*label, evald_a2);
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
      Val evald = eval(arg);
      return std::visit(overloads {
        [&](const Cons &c) { return heap.deref(c.car); },
        [](const auto &) { return Val::nil;},
      }, evald);
    }
    else if (form.s == "cdr") {
      Val evald = eval(arg);
      return std::visit(overloads {
        [&](const Cons &c) { return heap.deref(c.cdr); },
        [](const auto &) { return Val::nil; },
      }, evald);
    }
  }
  
  if (auto *holds_form = std::get_if<Cons>(&v)) {
    // handle n-ary special forms
    auto &car = heap.deref(holds_form->car);
    if (auto *form = std::get_if<Symbol>(&car)) {
      if (form->s == "progn") {
        auto tail = heap.deref(holds_form->cdr);
        Val evald = Val::nil;
        while (auto *next = std::get_if<Cons>(&tail)) {
          evald = eval(heap.deref(next->car));
          tail = heap.deref(next->cdr);
        }
        return evald;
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
