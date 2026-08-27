#include <iostream>
#include <print>
#include <string>
#include "interpreter.h"
#include "parser.h"

auto main(void) -> int {
  //std::string buffer{std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>()};
  Interpreter interpreter;
  std::string buffer = "(equal 1 2)";
  auto parse_result = lex_parse(buffer);

  if (!parse_result.has_value()) {
    std::println(std::cerr, "{}", parse_result.error());
    exit(1);
  }

  std::vector<Expr> exprs = std::move(parse_result.value());


  for (const auto &expr : exprs) {
    Val v = interpreter.read_in(expr);
    std::println("Expr: {}", expr);
    Val evald = interpreter.eval(v, interpreter.global_env);
    std::println("Val: {}", evald.show());
  }

  return 0;
}
