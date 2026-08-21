#include "expr.h"
#include "overloads.h"
#include <variant>
#include <print>

void PrintTo(const Expr &val, std::ostream *os) { *os << val.show(); }

auto Expr::show() const -> std::string {
  return std::visit(overloads{
  [](const String &v) { return std::format("(string {})", v.s); },
      [](const Symbol &v) { return std::format("(symbol {})", v.s); },
      [](const Int &v) { return std::format("(int {})", v.n); },
      [](const Nil &) { return std::format("nil"); }, [](const Cons &v) {
        return std::format("(cons {} {})", v.car->show(), v.cdr->show());
      }
  }, *this);
}
