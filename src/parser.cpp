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
      skip();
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
        .car = std::make_unique<Expr>(SymbolE{"`"}),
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

      // make ,x -> (, x) 
      return ConsE {
        .car = std::make_unique<Expr>(SymbolE{","}),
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
        .car = std::make_unique<Expr>(SymbolE{",@"}),
        .cdr = std::make_unique<Expr>(ConsE {
          .car = std::make_unique<Expr>(std::move(next_expr)),
          .cdr = std::make_unique<Expr>(NilE{})
        })
      };
    }
    return std::unexpected(std::format("Unknown Token {}", t.show()));
  }

  auto parse_tail() -> std::expected<Expr, std::string> {
    assert(!done());
    if (std::holds_alternative<RParen>(peek())) {
      skip();
      return Expr{NilE{}};
    }
    
    auto maybe_car = parse_one();
    if (!maybe_car.has_value())
      return maybe_car;
    Expr car = std::move(maybe_car.value());
    assert(!done());
    auto maybe_cdr = parse_tail();
    if (!maybe_cdr.has_value())
      return maybe_car;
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
