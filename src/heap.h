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
  
  auto dprint(const Val&) -> std::string;
  auto pprint(const Val&) -> std::string;

  auto display_memory_usage() -> std::string;
};
