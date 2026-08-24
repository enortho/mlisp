#pragma once
#include "val.h"
#include "expr.h"
#include "heap.h"
#include "env.h"

#include <optional>
struct Interpreter {
  Heap heap;
  Env env;
  
  Interpreter();

  auto read_in(const Expr &) -> Val;

  auto eval(Val &) -> Val;
  auto eval(const Expr &) -> Val;

  auto val_equal(const Val &v1, const Val &v2) -> bool;

private:
  auto handle_special_forms(Val &v) -> std::optional<Val>;  // use ptr instead of optional since optional can't hold reference
  auto get_sf_1args(Val &v) -> std::optional<std::tuple<Symbol&, Val&>>;
  auto get_sf_2args(Val &v) -> std::optional<std::tuple<Symbol&, Val&, Val&>>;
  auto get_sf_3args(Val &v) -> std::optional<std::tuple<Symbol&, Val&, Val&, Val&>>;
};
