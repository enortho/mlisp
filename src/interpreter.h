#pragma once
#include "val.h"
#include "expr.h"
#include "heap.h"
#include "env.h"
#include <istream>
#include <memory>
#include <optional>
#include <ostream>

struct Interpreter {
  Heap heap;
  std::shared_ptr<Env> global_env;
  bool show_memory_diagnostics{true};
  
  Interpreter();
  auto run_repl(std::istream &in, std::ostream &out, std::ostream &err) -> void;
  

  auto interpret(std::istream &src) -> Val;
  auto eval(Val &, const std::shared_ptr<Env> &) -> Val;
  auto eval(const Expr &) -> Val;
  auto read_in(const Expr &) -> Val;
  auto val_equal(const Val &v1, const Val &v2) -> bool;

  auto gc() -> void;

private:
  auto bind_primitives() -> void;
  auto handle_special_forms(Val &v, const std::shared_ptr<Env> &) -> std::optional<Val>;  
  auto get_sf_1args(Val &v) -> std::optional<std::tuple<Symbol&, Val&>>;
  auto get_sf_2args(Val &v) -> std::optional<std::tuple<Symbol&, Val&, Val&>>;
  auto get_sf_3args(Val &v) -> std::optional<std::tuple<Symbol&, Val&, Val&, Val&>>;
  auto get_nth(Val &, int n) -> std::optional<std::reference_wrapper<Val>>;
  
  /** Check if a val is a null-terminated chain of cons cells */
  auto is_proper_list(const Val &) -> bool;
};