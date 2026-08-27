#include "heap.h"
#include "overloads.h"
#include <format>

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

auto Heap::dprint(const Val &v) -> std::string {
  if (const auto *cons = std::get_if<Cons>(&v)) {
    return std::format("(cons {} {})", 
      dprint(deref(cons->car)),
      dprint(deref(cons->cdr)));
  }
  return v.show();
}

auto Heap::pprint(const Val &v) -> std::string {
  return std::visit(overloads {
    [](const Nil&) { return std::string("()"); },
    [](const Int &i) { return std::format("{}", i.n); },
    [](const String &s) { return std::format("\"{}\"", s.s); },
    [&](const Symbol &s) { return s.s; },
    [](const Closure &) { return std::string("<lambda>"); },
    [&](const Cons &cons) { 
      std::string s = std::format("({}", pprint(deref(cons.car)));
      Val guy = deref(cons.cdr);
      while (const auto *next = std::get_if<Cons>(&guy)) {
        std::string cons_printed = pprint(deref(next->car));
        s.push_back(' ');
        s.append(cons_printed);
        guy = deref(next->cdr);
      }

      if (const auto *_ = std::get_if<Nil>(&guy)) {
        s.push_back(')');
        return s;
      }

      s.push_back(' ');
      s.push_back('.');
      s.push_back(' ');
      s.append(pprint(guy));
      s.push_back(')');
      return s;
    }

  }, v);
  
}

auto Heap::display_memory_usage() -> std::string {
  auto total = memory.size();
  auto used = memory.size() - free_list.size();
  return std::format("Total Slots: {} | Used Slots: {}", total, used);
}