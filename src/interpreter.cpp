#include "interpreter.h"
#include "lptr.h"
#include "overloads.h"
#include <variant>

Interpreter::Interpreter() {
  memory.reserve(400);
}

auto Interpreter::eval(const Expr &expr) -> void {
  eval()
}