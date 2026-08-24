#pragma once
#include "val.h"
#include "unordered_set"

struct Heap {
  std::vector<Val> memory;
  std::unordered_set<int> free_list;
  
  Heap();

  auto deref(lptr) -> Val &;
  auto alloc(Val) -> lptr;
  auto mark() -> void;
  auto sweep() -> void;
};