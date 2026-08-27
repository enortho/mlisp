#pragma once
#include "val.h"
#include <unordered_set>
#include <vector>

struct Heap {
  std::vector<Val> memory;
  std::unordered_set<int> free_list;
  
  Heap();

  auto deref(lptr) -> Val &;
  auto alloc(Val) -> lptr;
  auto mark() -> void;
  auto sweep() -> void;
  auto show_val(const Val&) -> std::string;
};

auto heap_show_val(const Heap &, Val) -> std::string;