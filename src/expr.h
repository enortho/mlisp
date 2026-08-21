#pragma once
#include <variant>
#include <string>
#include <memory>
#include <format>
#include <vector>

struct Expr;

struct StringE {
  std::string s;
  bool operator==(const StringE &) const = default;
};

struct SymbolE {
  std::string s;
  bool operator==(const SymbolE &) const = default;
};

struct IntE {
  int n;
  bool operator==(const IntE &) const = default;
};

struct NilE {
  bool operator==(const NilE &) const = default;
};

struct ConsE {
  std::unique_ptr<Expr> car;
  std::unique_ptr<Expr> cdr;
  bool operator==(const ConsE &other) const;
};

using ExprBase = std::variant<StringE, SymbolE, IntE, NilE, ConsE>;

struct Expr : ExprBase {
  using ExprBase::variant;
  bool operator==(const Expr &) const = default;
  auto show() const -> std::string;
};

template <> struct std::formatter<Expr> {
 constexpr auto parse(format_parse_context &ctx) { return ctx.begin(); }
  auto format(const Expr &val, format_context &ctx) const {
    return std::format_to(ctx.out(), "{}", val.show());
  }
};

// for GTEST debug printing
void PrintTo(const Expr &val, std::ostream *os);

template <> struct std::formatter<std::vector<Expr>> {
  constexpr auto parse(format_parse_context &ctx) { return ctx.begin(); }
  auto format(const std::vector<Expr> &vals, format_context &ctx) const {
    auto out = ctx.out();
    out = std::format_to(out, "[");
    for (bool first = true; const auto &val : vals) {
      if (!first)
        out = std::format_to(out, " ");
      out = std::format_to(out, "{}", val.show());
      first = false;
    }
    return std::format_to(out, "]");
  }
};


auto exprlist() -> Expr;
template <typename ...Rest> auto exprlist(Expr first, Rest... rest) -> Expr {
  return Expr {
    ConsE {
      .car = std::make_unique<Expr>(std::move(first)),
      .cdr = std::make_unique<Expr>(exprlist(std::move(rest)...))
    }
  };
}

