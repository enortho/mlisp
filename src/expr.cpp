#include "expr.h"
#include "overloads.h"
#include <variant>
#include <format>

void PrintTo(const Expr &val, std::ostream *os) { *os << val.show(); }

auto Expr::show() const -> std::string {
  return std::visit(overloads{
    [](const StringE &v) { return std::format("(stringe {})", v.s); },
    [](const SymbolE &v) { return std::format("(symbole {})", v.s); },
    [](const IntE &v) { return std::format("(inte {})", v.n); },
    [](const NilE &) { return std::format("nile"); }, 
    [](const ConsE &v) {
      return std::format("(conse {} {})", v.car->show(), v.cdr->show());
    }
  }, *this);
}

bool ConsE::operator==(const ConsE &other) const {
  return *car == *other.car && *cdr == *other.cdr;
}

auto exprlist() -> Expr {
  return Expr{NilE{}};
}
