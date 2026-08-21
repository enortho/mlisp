#pragma once
#include "val.h"
#include "expr.h"
#include <unordered_map>
#include <vector>

struct Interpreter {
  std::vector<Val> memory;
  std::unordered_map<std::string, Val&> bindings;
  
  Interpreter();
  
  auto eval(const Expr &) -> void;
  auto eval(const Val &) -> void;
};
