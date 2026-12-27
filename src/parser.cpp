#include "parser.h"
#include "expr.h"
#include "lexer.h"
#include <expected>
#include <memory>
#include <span>
#include <utility>
#include <vector>
#include <cassert>
#include <string>
#include <variant>

struct Parser {
  const std::span<const Token> tokens;
  size_t pos{0};
  Parser(std::span<const Token> tokens) : tokens{tokens}, pos{0} {}

  auto skip() -> void {
    assert(!done());
    ++pos;
  }

  auto peek() -> const Token & {
    assert(!done());
    return tokens.at(pos);
  }

  auto done() -> bool { return pos >= tokens.size(); }

  auto parse_one() -> std::expected<Expr, std::string> {
    const Token t = peek();
    if (const auto *i = std::get_if<IntL>(&t)) {
      skip();
      return Expr{IntE{i->n}};
    } else if (const auto *s = std::get_if<SymbolL>(&t)) {
      skip();
      return Expr{SymbolE{s->s}};
    } else if (const auto *s = std::get_if<StringL>(&t)) {
      skip();
      return Expr{StringE{s->s}};
    } else if (std::holds_alternative<LParen>(t)) {
      // check that a . doesnt immediately follow
      skip();
      if (std::holds_alternative<Period>(peek())) {
        return std::unexpected(std::format("{}:{}: '.' cannot start a list", t.line, t.col));
      }
      return parse_tail();
    } else if (std::holds_alternative<RParen>(t)) {
      return std::unexpected(std::format("{}:{}: Unterminated )", t.line, t.col));
    } else if (std::holds_alternative<Quote>(t)) {
      skip();
      auto maybe_next_expr = parse_one();
      if (!maybe_next_expr.has_value()) return maybe_next_expr;
      Expr next_expr = std::move(maybe_next_expr.value());

      // make 'x -> (quote x)
      return ConsE{
        .car = std::make_unique<Expr>(SymbolE{"quote"}), 
        .cdr = std::make_unique<Expr>(ConsE{.car = std::make_unique<Expr>(std::move(next_expr)), .cdr = std::make_unique<Expr>(NilE{})})
      };
    } else if (std::holds_alternative<Quasiquote>(t)) {
      /* `(e1 e2 ... en) -> (` (e1 e2 ... en))\
         `a -> (` a) 
       */
      skip();
      auto maybe_next_expr = parse_one();
      if (!maybe_next_expr.has_value()) return maybe_next_expr;
      Expr next_expr = std::move(maybe_next_expr.value());
      return ConsE {
        .car = std::make_unique<Expr>(SymbolE{"quasiquote"}),
        .cdr = std::make_unique<Expr>(ConsE {
          .car = std::make_unique<Expr>(std::move(next_expr)),
          .cdr = std::make_unique<Expr>(NilE{})
        })
      };
    }
    else if (std::holds_alternative<Unquote>(t)) {
      skip();
      auto maybe_next_expr = parse_one();
      if (!maybe_next_expr.has_value()) return maybe_next_expr;
      Expr next_expr = std::move(maybe_next_expr.value());

      // make ,x -> (unquote x) 
      return ConsE {
        .car = std::make_unique<Expr>(SymbolE{"unquote"}),
        .cdr = std::make_unique<Expr>(ConsE {
          .car = std::make_unique<Expr>(std::move(next_expr)),
          .cdr = std::make_unique<Expr>(NilE{}),
        })
      };
    }
    else if (std::holds_alternative<UnquoteSplice>(t)) {
      skip();
      auto maybe_next_expr = parse_one();
      if (!maybe_next_expr) return maybe_next_expr;
      Expr next_expr = std::move(maybe_next_expr.value());
      // make ,@x -> (,@ x)
      return ConsE {
        .car = std::make_unique<Expr>(SymbolE{"unquotesplice"}),
        .cdr = std::make_unique<Expr>(ConsE {
          .car = std::make_unique<Expr>(std::move(next_expr)),
          .cdr = std::make_unique<Expr>(NilE{})
        })
      };
    }
    else if (std::holds_alternative<Period>(t)) {
      // period should only show up in a list like (a b . c), handled in parse_tail
      return std::unexpected(std::format("Bad place for {}", t.show()));
    }
    return std::unexpected(std::format("Unknown Token {}", t.show()));
  }

  auto parse_tail() -> std::expected<Expr, std::string> {
    assert(!done());

    const Token &t = peek();
    if (std::holds_alternative<RParen>(t)) {
      skip();
      return Expr{NilE{}};
    }

    // check in parse_one LParen branch that there is an element before if this is at a period
    if (std::holds_alternative<Period>(t)) {
      skip();
      if (done() || std::holds_alternative<RParen>(peek())) {
        return std::unexpected(std::format("{}:{}: Expected expression after '.'", t.line, t.col));
      }
      auto tail = parse_one();
      if (!tail.has_value()) return tail;
      auto &hi = peek();
      if (done()) {
        return std::unexpected(std::format("{}.{}: Unterminated list", hi.line, hi.col));
      }
      if (!std::holds_alternative<RParen>(hi)) {
        return std::unexpected(std::format("{}.{}: Expected ')' after dotted list", hi.line, hi.col));
      }
      skip();
      return tail;
    }
    
    auto maybe_car = parse_one();
    if (!maybe_car.has_value())
      return maybe_car;
    Expr car = std::move(maybe_car.value());
    assert(!done());
    auto maybe_cdr = parse_tail();
    if (!maybe_cdr.has_value())
      return maybe_cdr;
    Expr cdr = std::move(maybe_cdr.value());
    
    
    return Expr {
      ConsE{std::make_unique<Expr>(std::move(car)), std::make_unique<Expr>(std::move(cdr))}
    };
  }
};


auto parse(std::span<const Token> tokens)
    -> std::expected<std::vector<Expr>, std::string> {
  Parser p(tokens);
  std::vector<Expr> vals;
  while (!p.done()) {
    auto maybe_lisp_val = p.parse_one();
    if (!maybe_lisp_val.has_value())
      return std::unexpected(maybe_lisp_val.error());

    vals.push_back(std::move(maybe_lisp_val.value()));
  }
  
  return vals;
}

auto lex_parse(std::string_view src)
    -> std::expected<std::vector<Expr>, std::string> {
  auto res = lex(src);
  if (!res.has_value())
    return std::unexpected(res.error());
  return parse(res.value());
}
