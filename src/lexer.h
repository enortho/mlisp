#pragma once
#include <string>
#include <string_view>
#include <variant>
#include <ostream>
#include <vector>
#include <expected>

struct LParen {
  bool operator==(const LParen&) const = default;
};
struct RParen {
  bool operator==(const RParen&) const = default;
};
struct IntL {
  int n;
  bool operator==(const IntL&) const = default;
};
struct StringL {
  std::string s;
  bool operator==(const StringL&) const = default;
};
struct SymbolL {
  std::string s;
  bool operator==(const SymbolL&) const = default;
};
struct Quote {
  bool operator==(const Quote&) const = default;
};
// `
struct Quasiquote {
  bool operator==(const Quasiquote&) const = default;
};
// ,
struct Unquote {
  bool operator==(const Unquote &) const = default;
};
// ,@
struct UnquoteSplice {
  bool operator==(const UnquoteSplice &) const = default;
};

struct Period {
  bool operator==(const Period &) const = default;
};

using TokenBase = std::variant<LParen, RParen, IntL, StringL, SymbolL, Quote, Quasiquote, Unquote, UnquoteSplice, Period>;

struct Token : TokenBase {
  using TokenBase::variant;
  int line{1};
  int col{0};
  auto show() const -> std::string;
  bool operator==(const Token &) const = default;
  Token(int line, int col, TokenBase val) : TokenBase{std::move(val)}, line{line}, col{col}  {}
};

void PrintTo(const Token &token, std::ostream *os);

auto lex(std::string_view src) -> std::expected<std::vector<Token>, std::string>;
