#include "lexer.h"
#include "overloads.h"
#include <cassert>
#include <string>
#include <variant>
#include <string>
#include <print>

struct Lexer : Located {
  std::string_view src;
  int i;
  explicit Lexer(std::string_view src) : Located{1,0}, src{src}, i{0} {}

  auto advance() -> char {
    assert(!done());
    char current = src.at(i);
    if (current == '\n') {
      ++line;
      col = 0;
    }
    ++i;
    return current;
  }
  auto skip() -> void {
    assert(!done());
    if (peek() == '\n') {
      ++line;
      col = 0;
    }
    ++i;
  }
  auto peek() const -> char {
    assert(!done());
    return src.at(i);
  }
  auto done() const -> bool {
    return static_cast<size_t>(i) >= src.length();
  }
};

auto Lexeme::show() const -> std::string {
  return std::visit(overloads {
      [](const DQuote &) { return std::string("\""); },
      [](const LParen &) { return std::string("("); },
      [](const RParen &) { return std::string(")"); },
      [](const IntL &l) { return std::format("{}", l.n); },
      [](const SymbolL &l) { return std::format("{}", l.s); },
    }, *this);
}

auto is_whitespace(char c) -> bool {
  return c == '\n' || c == '\t' || c == ' ' || c == '\r';
}

auto is_numeric(char c) -> bool {
  return '0' <= c && c <= '9';
}

auto lex(std::string_view src) -> std::vector<Lexeme> {
  Lexer l(src);
  std::vector<Lexeme> vals;

  while (!l.done()) {
    while (!l.done() && is_whitespace(l.peek())) {
      l.advance();
    }
    char c = l.peek();
    std::println("{}", c);
    if (c == '(') {
      vals.emplace_back(LParen(l.line, l.col));
      l.skip();
    }
    else if (c == ')') {
      vals.emplace_back(RParen(l.line, l.col));
      l.skip();
    } else if (c == '"') {
      vals.emplace_back(DQuote(l.line, l.col));
      l.skip();
    } else if (is_numeric(c)) {
      std::string int_str;

      while (!l.done() && is_numeric(c = l.peek())) {
        int_str.push_back(c);
        l.skip();
      }

      int n = std::stoi(int_str);
      vals.push_back(IntL(l.line, l.col, n));
    } else if (!is_whitespace(c)) {

      std::string symbol;
      while (!l.done() && !is_whitespace(c = l.peek()) && c != '(' && c != ')' && c != '"') {
        symbol.push_back(c);
        l.skip();
      }

      vals.push_back(SymbolL(l.line, l.col, std::move(symbol)));
    }
  }

  return vals;
}
