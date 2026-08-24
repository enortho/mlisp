#include "heap.h"

Heap::Heap() : memory{}, free_list{} {

}

auto Heap::deref(lptr ptr) -> Val & {
  return memory.at(ptr());
}

auto Heap::alloc(Val v) -> lptr {
  int index_placed_at;
  if (free_list.empty()) {
    memory.push_back(v); // copy
    index_placed_at = memory.size() - 1;
  }
  else {
    // pop out first element from the set
    auto node = free_list.extract(free_list.begin());
    index_placed_at = node.value();
    memory.at(index_placed_at) = v; // copy
  }
  return lptr{index_placed_at};
}

auto Heap::mark() -> void {
  for (auto &val : memory) {
    val.reachable = false;
  }
}

auto Heap::sweep() -> void {
  for (int i{0}; const auto &val : memory) {
    if (!val.reachable) {
      free_list.insert(i);
    }
    ++i;
  }
}