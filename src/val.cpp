#include "val.h"
#include "heap.h"
#include "overloads.h"
#include <variant>
#include <format>

auto Val::show() const -> std::string {
  return std::visit(overloads {
    [](const Int &i) { return std::format("(int {})", i.n); },
    [](const String &s) { return std::format("(string {})", s.s); },
    [](const Symbol &s) { return std::format("(symbol {})", s.s); },
    [](const Nil &) { return std::string("nil"); },
    [](const Cons &c) { return std::format("(cons {} {})", c.car(), c.cdr()); },
    [](const Closure &) { return std::string("<lambda>"); },
    [](const PrimitiveFn &pfn) { return std::format("<builtin:{}>", pfn.debug_name); },
    [](const Macro &) { return std::format("<macro>"); }
  }, *this);
}

auto Val::is_nil() const -> bool {
  return std::visit(overloads {
    [](const Nil&) { return true; },
    [](const auto&) { return false; },
  }, *this);
}

constexpr Val Val::nil = Val{Nil{}};

void PrintTo(const Val &val, std::ostream *os) {
  *os << val.show();
}

auto vector_from_cons(const Val &cons, const Heap &heap) -> std::vector<Val> {
  using std::vector;
  vector<Val> values;
  Val cons_ = cons;
  while (const Cons *c = std::get_if<Cons>(&cons_)) {
    const auto &list_element = heap.deref(c->car);
    values.push_back(list_element);
    cons_ = heap.deref(c->cdr);
  }

  if (std::holds_alternative<Nil>(cons_)) {
    return values;
  }

  throw std::runtime_error(std::format("Not a proper list: {}", heap.pprint(cons)));

}