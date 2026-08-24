#pragma once
#include "val.h"
#include "expr.h"
#include <map>
#include <optional>
#include <vector>

struct Interpreter {
  std::vector<Val> heap;
  std::vector<int> heap_free_list;
  
  std::map<std::string, lptr, std::less<>> bindings;  // pass in std::less explicitly to allow indexing with string_view
  
  Interpreter();

  auto read_in(const Expr &) -> Val;

  auto eval(Val &) -> Val;
  auto eval(const Expr &) -> Val;
  auto lookup(const Symbol &label) -> Val;

  // heap things
  auto alloc(Val val) -> lptr;
  auto deref(lptr ptr) -> Val&;
  auto deref(lptr ptr) const -> const Val &;
  auto gc() -> void;

  auto val_equal(const Val &v1, const Val &v2) -> bool;

private:
  auto handle_special_forms(Val &v) -> std::optional<Val>;  // use ptr instead of optional since optional can't hold reference
  auto get_list1(Val &v) -> std::optional<std::tuple<Val&>>;
  auto get_list2(Val &v) -> std::optional<std::tuple<Val&, Val&>>;
  auto get_list3(Val &v) -> std::optional<std::tuple<Val&, Val&, Val&>>;
  auto get_list4(Val &v) -> std::optional<std::tuple<Val&, Val&, Val&, Val&>>;
};
