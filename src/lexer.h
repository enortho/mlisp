#pragma once
#include <string>
#include <string_view>
#include <variant>
#include <vector>


struct Located {
  int line{1};
  int col{0};
  Located(int line, int col) : line{line}, col{col} {}
};

struct LParen : Located {
  LParen(int line, int col) : Located{line, col} {}
};
struct RParen : Located {
  RParen(int line, int col) : Located{line, col} {}
};
struct DQuote : Located {
  DQuote(int line, int col) : Located{line, col} {}
};
struct IntL : Located {
  int n;
  IntL(int line, int col, int n) : Located{line, col}, n{n} {}
};
struct SymbolL : Located {
  std::string s;
  SymbolL(int line, int col, std::string s) : Located{line, col}, s{s} {}
};
struct Lexeme : std::variant<LParen, RParen, DQuote, IntL, SymbolL> {
  using variant::variant;
  auto show() const -> std::string;
};

auto lex(std::string_view src) -> std::vector<Lexeme>;
