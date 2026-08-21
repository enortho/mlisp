#pragma once
#include <variant>
#include <string>
#include <memory>
#include <format>
#include <vector>

struct Expr;

struct String {
  std::string s;
  bool operator==(const String &) const = default;
};

struct Symbol {
  std::string s;
  bool operator==(const Symbol &) const = default;
};

struct Int {
  int n;
  bool operator==(const Int &) const = default;
};

struct Nil {
  bool operator==(const Nil &) const = default;
};

struct Cons {
  std::unique_ptr<Expr> car;
  std::unique_ptr<Expr> cdr;
  bool operator==(const Cons &) const = default;
};

using ExprBase = std::variant<String, Symbol, Int, Nil, Cons>;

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

