#include <fstream>
#include <iostream>
#include "interpreter.h"
#include <filesystem>

auto main(int argc, char *argv[]) -> int {
  Interpreter interpreter;
  if (argc == 1) {
    interpreter.run_repl(std::cin, std::cout, std::cerr);
  }
  else if (argc == 2) {
    auto filepath = std::filesystem::path(argv[1]);
    std::ifstream fs{filepath};
    if (!fs.is_open()) {
      std::println(std::cerr, "ERROR: Cannot open file {}", filepath.string());
      return 1;
    }
    interpreter.interpret(fs);
  }
  return 0;
}
