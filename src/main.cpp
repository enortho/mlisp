#include <print>
#include "lexer.h"
#include "parser.h"

auto main() -> int {
  auto lexemes = lex("(hi 3232 \"esme 323\" ((()");
  auto vals = parse(lexemes);
  std::println("-----");
  for (const auto &lexeme : lexemes) {
    std::println("{}", lexeme.show());
  }

  return 0;
}
