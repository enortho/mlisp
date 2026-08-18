#include "parser.h"
#include "lispval.h"
#include "lexer.h"
#include "overloads.h"
#include <expected>
#include <memory>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>
#include <cassert>
#include <print>
#include <string>
#include <variant>
#include <optional>

struct Parser {
  const std::span<Token> tokens;
  size_t pos{0};
  Parser(const std::span<Token> &tokens) : tokens{tokens}, pos{0} {}

  auto skip() -> void {
    assert(!done());
    ++pos;
  }

  auto peek() -> const Token & {
    assert(!done());
    return tokens.at(pos);
  }

  auto done() -> bool { return pos >= tokens.size(); }

  auto parse_one() -> std::expected<LispVal, std::string> {
    const Token t = peek();
    if (const auto *i = std::get_if<IntL>(&t)) {
      return LispVal{Int{i->n}};
    } else if (const auto *s = std::get_if<SymbolL>(&t)) {
      return LispVal{Symbol{s->s}};
    } else if (const auto *s = std::get_if<StringL>(&t)) {
      return LispVal{String{s->s}};
    } else if (std::holds_alternative<LParen>(t)) {
      skip();
      return parse_tail();
    } else if (std::holds_alternative<RParen>(t)) {
      return std::unexpected(std::format("{}:{}: Unterminated )", t.line, t.col));
    }
    return std::unexpected(std::format("Unknown Token {}", t.show()));
  }

  auto parse_tail() -> std::expected<LispVal, std::string> {
    assert(!done());
    if (std::holds_alternative<RParen>(peek())) {
      skip();
      return LispVal{Nil{}};
    }
    
    auto maybe_car = parse_one();
    if (!maybe_car.has_value())
      return std::unexpected(std::move(maybe_car.error()));
    LispVal car = std::move(maybe_car.value());
    auto maybe_cdr = parse_tail();
    if (!maybe_cdr.has_value())
      return std::unexpected(std::move(maybe_cdr.error()));
    LispVal cdr = std::move(maybe_cdr.value());
    
    
    return LispVal {
      Cons{std::make_unique<LispVal>(std::move(car)), std::make_unique<LispVal>(std::move(cdr))}
    };
  }
};


auto parse(const std::span<Token> &tokens)
    -> std::expected<std::vector<LispVal>, std::string> {
  Parser p(tokens);
  std::vector<LispVal> vals;
  while (!p.done()) {
    auto maybe_lisp_val = p.parse_one();
    if (!maybe_lisp_val.has_value())
      return std::unexpected(maybe_lisp_val.error());

    vals.push_back(std::move(maybe_lisp_val.value()));
  }
  
  return vals;
}
