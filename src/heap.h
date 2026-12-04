#pragma once
#include "val.h"
#include <unordered_set>
// deque has fast random access, fast pushing at either end,
// less moving than vector, and don't care if vals are consecutive in memory or not
#include <deque> 

struct Heap {
  std::deque<Val> memory;
  std::unordered_set<int> free_list;  // indexes into memory
  
  Heap();

  auto deref(lptr) -> Val &;
  auto deref(lptr) const -> const Val &;
  auto alloc(Val) -> lptr;
  auto mark() -> void;
  auto mark_as_reachable(lptr) -> void;
  auto mark_as_reachable(Env &) -> void;
  auto sweep() -> void;
  
  auto dprint(const Val&) -> std::string;
  /** pretty-print lisp value */
  auto pprint(const Val&) const -> std::string;

  auto value_equal(const Val &, const Val &) -> bool;

  auto display_memory_usage() const -> std::string;
  auto total_slots() const -> size_t;
  auto used_slots() const -> size_t;
};
