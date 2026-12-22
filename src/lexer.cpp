#include "lexer.h"
#include "overloads.h"
#include <cassert>
#include <ostream>
#include <string>
#include <variant>
#include <string>
#include <print>

struct Lexer {
  std::string_view src;
  int line{1}, col{0};
  int i{0};
  explicit Lexer(std::string_view src) : src{src}, line{1}, col{0}, i{0} {}

  auto advance() -> char {
    assert(!done());
    char current = peek();
    if (current == '\n') {
      ++line;
      col = 0;
    } else {
      ++col;
    }
    ++i;

    return current;
  }
  
  auto skip() -> void {
    assert(!done());
    if (peek() == '\n') {
      ++line;
      col = 0;
    } else {
      ++col;
    }
    ++i;
  }
  
  auto peek() const -> char {
    assert(!done());
    return src.at(i);
  }

  auto hasnext() const -> char {
    return static_cast<size_t>(i) <= src.length() - 2;
  }
  auto peeknext() const -> char {
    assert(hasnext());
    return src.at(i + 1);
  }
  
  auto done() const -> bool {
    return static_cast<size_t>(i) >= src.length();
  }
};

auto Token::show() const -> std::string {
  return std::visit(overloads{
    [&](const LParen &) { return std::format("(lparen{}.{})", line, col); },
    [&](const RParen &) { return std::format("(rparen{}.{})", line, col); },
    [&](const IntL &l) {
      return std::format("(int{}.{} {})", line, col, l.n);
    },
    [&](const SymbolL &l) {
      return std::format("(symbol{}.{} {})", line, col, l.s);
    },
    [&](const StringL &l) {
      return std::format("(string{}.{} {})", line, col, l.s);
    },
    [&](const Quote &) {
      return std::format("(quote{}.{})", line, col);
    },
    [&](const Quasiquote &) {
      return std::format("(quasi{}.{})", line, col);
    },
    [&](const Unquote &) {
      return std::format("(unquote{}.{})", line, col);
    },
    [&](const UnquoteSplice &) {
      return std::format("(splice{}.{})", line, col);
    },
    [&](const Period &) {
      return std::format("(period{}.{})", line, col);
    }
  }, *this);
}

/** Debug print for GTest */
void PrintTo(const Token &token, std::ostream *os) { *os << token.show(); }

auto is_whitespace(char c) -> bool {
  return c == '\n' || c == '\t' || c == ' ' || c == '\r';
}

auto is_numeric(char c) -> bool { return '0' <= c && c <= '9'; }

auto lex(std::string_view src) -> std::expected<std::vector<Token>, std::string> {
  Lexer l(src);
  std::vector<Token> vals;

  while (!l.done()) {
    while (!l.done() && is_whitespace(l.peek())) {
      l.skip();
    }
    if (l.done()) return vals;
    int start_line = l.line;
    int start_col = l.col;
    char c = l.peek();
    if (c == '(') {
      vals.emplace_back(start_line, start_col, LParen{});
      l.skip();
    }
    else if (c == ')') {
      vals.emplace_back(start_line, start_col, RParen{});
      l.skip();
    } else if (c == '\'') {
      vals.emplace_back(start_line, start_col, Quote{});
      l.skip();
    } else if (c == '`') {
      vals.emplace_back(start_line, start_col, Quasiquote{});
      l.skip();
    } else if (c == '.') {
      vals.emplace_back(start_line, start_col, Period());
      l.skip();
    } else if (c == ',') {
      l.skip();
      // could be either Unquote or UnquoteSplice
      if (!l.done() && l.peek() == '@') {
        vals.emplace_back(start_line, start_col, UnquoteSplice{});
        l.skip();
      }
      else {
        vals.emplace_back(start_line, start_col, Unquote{});
      }
    } else if (c == '"') {
      l.skip();

      std::string s;
      while (!l.done()) {
        c = l.peek();
        if (c == '"') {
          l.skip(); // skip over ending quote
          break;
        }
        s.push_back(c);
        l.skip();
      }
      if (l.done() && c != '"') {
        return std::unexpected(std::format("StringE at {}:{} unclosed", start_line, start_col));
      }
      vals.emplace_back(start_line, start_col, StringL(std::move(s)));
    } else if (is_numeric(c) || (c == '-' && l.hasnext() && is_numeric(l.peeknext()))) {
      //  ^look for - and accept it only if there is a digit afterwards
      std::string int_str;
      if (c == '-') {
        int_str.push_back('-');
        l.skip();
      }

      while (!l.done() && is_numeric(c = l.peek())) {
        int_str.push_back(c);
        l.skip();
      }

      int n = std::stoi(int_str);
      vals.emplace_back(start_line, start_col, IntL(n));
    } else if (!is_whitespace(c)) {

      std::string symbol;
      while (!l.done() && !is_whitespace(c = l.peek()) && c != '(' && c != ')' && c != '"') {
        symbol.push_back(c);
        l.skip();
      }

      vals.emplace_back(start_line, start_col, SymbolL(std::move(symbol)));
    }
  }

  return vals;
}
