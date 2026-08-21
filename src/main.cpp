#include <iostream>
#include <print>
#include <string>
#include "interpreter.h"
#include "lexer.h"
#include "parser.h"

auto main(void) -> int {
  auto lex_result = lex("1 \"hi hi 1 ()");

  std::string buffer{std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>()};

  auto parse_result = lex_parse(buffer);

  if (!parse_result.has_value()) {
    std::println(std::cerr, "{}", parse_result.error());
    exit(1);
  }

  std::vector<Expr> exprs = std::move(parse_result.value());

  Interpreter interpreter;

  for (const auto &expr : exprs) {
    auto val = Val::from_expr(expr);
    interpreter.eval(expr);
  }
  std::println("{}", exprs);

  return 0;
}
