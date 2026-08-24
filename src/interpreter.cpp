#include "interpreter.h"
#include "lptr.h"
#include "overloads.h"
#include <print>
#include <cassert>
#include <variant>
#include <map>

Interpreter::Interpreter() : heap{}, heap_free_list{}, bindings{} {

}

auto Interpreter::read_in(const Expr &expr) -> Val {
  return std::visit(overloads {
    [](const NilE &) { return Val{Nil{}}; },
    [](const IntE &i) { return Val{Int{i.n}}; },
    [](const SymbolE &s) { return Val{Symbol(s.s)}; },
    [](const StringE &s) { return Val{String(s.s)};},
    [&](const ConsE &cons) { 
      lptr allocd_car = alloc(read_in(*cons.car)); // copy from the expr is okay<3
      lptr allocd_cdr = alloc(read_in(*cons.cdr));
      return Val{Cons{.car=allocd_car, .cdr=allocd_cdr}};
    }
  }, expr);  
}

auto Interpreter::lookup(const Symbol &label) -> Val {
  auto it = bindings.find(label.s);
  if (it != bindings.end()) {
    lptr ptr = it->second;
    return deref(ptr);
  }
  return Val{Nil{}};
}

auto Interpreter::alloc(Val val) -> lptr {
  int index_put_at;
  if (heap_free_list.empty()) {
    heap.push_back(std::move(val));
    index_put_at = heap.size() - 1;
  } else {
    index_put_at = heap_free_list.back();
    heap_free_list.pop_back();

    heap.at(index_put_at) = std::move(val);
  }

  return lptr(index_put_at);
}

auto Interpreter::deref(lptr ptr) -> Val & {
  return heap.at(ptr());
}

auto Interpreter::gc() -> void {
}

auto Interpreter::val_equal(const Val &v1, const Val &v2) -> bool {
  // regular == should work as needed for non-cons values
  // for cons values chase the references
  return v1 == v2 || std::visit(overloads {
    [&](const Cons &c1) {
      if (const Cons *c2 = std::get_if<Cons>(&v2)) {
        bool cars_equal = val_equal(deref(c1.car), deref(c2->car));
        if (!cars_equal) return false;
        return val_equal(deref(c1.cdr), deref(c2->cdr));
      }
      return false;
    },
    [&](const auto &) { return false; },
  }, v1);
}

auto Interpreter::eval(Val &val) -> Val {
  if (auto *symbol = std::get_if<Symbol>(&val)) {
    return lookup(*symbol);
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
  if (auto maybe_4_vals = get_list4(v)) {
    auto [form, arg1, arg2, arg3] = maybe_4_vals.value();
    if (const auto *sym = std::get_if<Symbol>(&form)) {
      const std::string &form_name = sym->s;
      if (form_name == "if") {
        const Val &condition = eval(arg1);
        if (condition.is_nil()) {
          return eval(arg3);
        }
        else {
          return eval(arg2);
        }
      }
    }
  }
  else if (auto maybe_3_vals = get_list3(v)) {
    auto [form, arg1, arg2] = maybe_3_vals.value();
    if (const auto *sym = std::get_if<Symbol>(&form)) {
      const std::string &form_name = sym->s;
      if (form_name == "equal") {
        const auto a1 = eval(arg1);
        const auto a2 = eval(arg2);
        if (val_equal(a1, a2)) {
          return Val{Symbol("t")};
        }
        return Val{Nil{}};
      }
      else if (form_name == "cons") {
        const Val a1 = eval(arg1);
        const Val a2 = eval(arg2);
        return Val{Cons{.car=alloc(a1), .cdr=alloc(a2)}};
      }
    }
  }
  else if (auto maybe_2_vals = get_list2(v)) {
    auto [form, arg] = maybe_2_vals.value();
    if (const auto *sym = std::get_if<Symbol>(&form)) {
      const std::string &form_name = sym->s;
      if (form_name == "quote") {
        return arg;
      }
      else if (form_name == "car") {

      }
    }
  }
  return {};
}


auto Interpreter::get_list1(Val &v) -> std::optional<std::tuple<Val&>> {
  if (const auto *cons = std::get_if<Cons>(&v)) {
    return {deref(cons->car)};
  }
  return {};
}

auto Interpreter::get_list2(Val &v) -> std::optional<std::tuple<Val&, Val&>> {
  if (auto *cons1 = std::get_if<Cons>(&v)) {
    auto &cdr = deref(cons1->cdr);
    if (auto cons2 = std::get_if<Cons>(&cdr)) {
      return {{deref(cons1->car), deref(cons2->car)}};
    }
  }
  return {};
}

auto Interpreter::get_list3(Val &v) -> std::optional<std::tuple<Val&, Val&, Val&>> {
  if (auto *cons1 = std::get_if<Cons>(&v)) {
    auto &cdr = deref(cons1->cdr);
    if (auto *cons2 = std::get_if<Cons>(&cdr)) {
      auto &cddr = deref(cons2->cdr);
      if (auto *cons3 = std::get_if<Cons>(&cddr)) {
        return {{deref(cons1->car), deref(cons2->car), deref(cons3->car)}};
      }
    }
  }
  return {};
}

auto Interpreter::get_list4(Val &v) -> std::optional<std::tuple<Val&, Val&, Val&, Val&>> {
  if (auto *cons1 = std::get_if<Cons>(&v)) {
    auto &cdr = deref(cons1->cdr);
    if (auto *cons2 = std::get_if<Cons>(&cdr)) {
      auto &cddr = deref(cons2->cdr);
      if (auto *cons3 = std::get_if<Cons>(&cddr)) {
        auto &cdddr = deref(cons3->cdr);
        if (auto *cons4 = std::get_if<Cons>(&cdddr)) {
          return {{deref(cons1->car), deref(cons2->car), deref(cons3->car), deref(cons4->car)}};
        }
      }
    }
  }
  return {};
}