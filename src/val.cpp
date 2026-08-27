#include "val.h"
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
    [](const Closure &) { return std::string("<lambda>"); }

  }, *this);
}

auto Val::is_nil() const -> bool {
  return std::visit(overloads {
    [](const Nil&) { return true; },
    [](const auto&) { return false; },
  }, *this);
}

const Val Val::nil = Val{Nil{}};

void PrintTo(const Val &val, std::ostream *os) {
  *os << val.show();
}