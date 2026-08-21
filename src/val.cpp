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
    [](const Cons &c) { return std::format("(cons {}, {})", c.car(), c.cdr()); }
  }, *this);
}


auto Val::from_expr(const Expr &expr) -> Val {
  return std::visit(overloads {
    [](const NilE &) { return Val{Nil{}}; },
    [](const IntE &i) { return Val{Int{i.n}}; },
    [](const SymbolE &s) { return Val{Symbol(s.s)}; },
    [](const StringE &s) { return Val{String(s.s)};},
    [](const ConsE &) { return Val{Cons{lptr{0},lptr{0}}}; }
  }, expr);
}
