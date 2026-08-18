#include <iostream>
#include <print>
#include "lexer.h"
#include "parser.h"

auto main(int argc, char **argv) -> int {
  auto lex_result = lex("1 \"hi hi 1 ()");
  if (!lex_result.has_value()) {
    std::println(std::cerr, "{}", lex_result.error());
    return 1;
  }
  auto tokens = lex_result.value();
  
  std::println("-----");
  for (const auto &token : tokens) {
    std::println("{}", token.show());
  }

  return 0;
}
