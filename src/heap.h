#pragma once
#include "val.h"
#include <unordered_set>
// deque has fast random access, fast pushing at either end,
// less moving than vector, and don't care if vals are consecutive in memory or not
#include <deque> 

struct Heap {
  std::deque<Val> memory;
  std::unordered_set<int> free_list;
  
  Heap();

  auto deref(lptr) -> Val &;
  auto alloc(Val) -> lptr;
  auto mark() -> void;
  auto mark_as_reachable(lptr) -> void;
  auto mark_as_reachable(Env &) -> void;
  auto sweep() -> void;
  
  auto dprint(const Val&) -> std::string;
  auto pprint(const Val&) -> std::string;

  auto display_memory_usage() const -> std::string;
  auto total_slots() const -> size_t;
  auto used_slots() const -> size_t;
};
