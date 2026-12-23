#include "heap.h"
#include "overloads.h"
#include <format>
#include "env.h"

Heap::Heap() : memory{}, free_list{} {

}

auto Heap::deref(lptr ptr) -> Val & {
  return memory.at(ptr());
}
auto Heap::deref(lptr ptr) const -> const Val & {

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
  for (int i{0}; auto &val : memory) {
    if (!val.reachable) {
      free_list.insert(i);
      if (std::holds_alternative<Closure>(val)){
        // ugliness: closures use shared_ptrs instead of my own heap thing to manage the nested environments.
        // so we actually need to more properly delete the val to actually lower the ref_count if we want
        // a hope of freeing the memory (im still not sure if shared_ptr is correct to manage the environments or if
        // we can get into a circular mess with that or not. bleh.)
        // - think this doesnt really matter that much actually since it will be cleaned up when
        //   it gets overriden by a later allocation, but its probably nicer/easier to debug if they are 
        //   destroyed sooner rather than later
        val = Val::nil;
      }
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

auto Heap::pprint(const Val &v) const -> std::string {
  return std::visit(overloads {
    [](const Nil&) { return std::string("()"); },
    [](const Int &i) { return std::format("{}", i.n); },
    [](const String &s) { return std::format("\"{}\"", s.s); },
    [&](const Symbol &s) { return s.s; },
    [](const Closure &) { return std::string("<lambda>"); },
    [](const PrimitiveFn &) { return std::string("<lambda>"); },
    [](const Macro &) { return std::string("<macro>"); },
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

      s.append(" . ");
      s.append(pprint(guy));
      s.push_back(')');
      return s;
    }

  }, v);
  
}

auto Heap::total_slots() const -> size_t {
  return memory.size();
}
auto Heap::used_slots() const -> size_t {
  return memory.size() - free_list.size();
}

auto Heap::display_memory_usage() const -> std::string {
  auto total = total_slots();
  auto used = used_slots();
  return std::format("Total Slots: {} | Used Slots: {} | #Envs: {}", total, used, Env::TOTAL_COUNT);
}

auto Heap::value_equal(const Val &v1, const Val &v2) -> bool {
  // regular == should MOSTLY work as needed for non-cons values. the exception is if reachable is different which may be true if one value is allocd and one is not
  // for cons values chase the references
  return v1 == v2 || std::visit(overloads {
    [&](const Cons &c1, const Cons &c2) {
      bool cars_equal = value_equal(deref(c1.car), deref(c2.car));
      if (!cars_equal) return false;
      return value_equal(deref(c1.cdr), deref(c2.cdr));
    },
    [](const Nil &, const Nil &) { return true; },
    [](const Int &i1, const Int &i2) { return i1.n == i2.n; },
    [](const Symbol &s1, const Symbol &s2) { return s1.s == s2.s; },
    [](const String &s1, const String &s2) { return s1.s == s2.s; },
    [](const Closure &a, const Closure &b) {
      return a.base.env == b.base.env && a.base.body == b.base.body;
    },
    [](const Macro &a, const Closure &b) {
      return a.base.env == b.base.env && a.base.body == b.base.body;
    },
    [](const PrimitiveFn &p1, const PrimitiveFn &p2) {
      return p1.debug_name == p2.debug_name;
    },
    [](const auto &, const auto &) { return false; },
  }, v1, v2);
}

auto Heap::mark_as_reachable(lptr ptr) -> void {
  if (ptr.is_null()) return;
  Val &val = deref(ptr);
  if (val.reachable) return; // this node was already marked reachable
  val.reachable = true;

  std::visit(overloads {
    [&](const Nil &) { },
    [&](const Int &) { },
    [&](const Symbol &) { },
    [&](const String &) { },
    [&](const Cons &cons) { 
      mark_as_reachable(cons.car);
      mark_as_reachable(cons.cdr);
    },
    [&](Closure &closure) {
      mark_as_reachable(closure.base.body);
      mark_as_reachable(*closure.base.env);
    },
    [&](Macro &macro) {
      mark_as_reachable(macro.base.body);
      mark_as_reachable(*macro.base.env);
    },
    [&](PrimitiveFn &) {}
  }, val);
}

auto Heap::mark_as_reachable(Env &env) -> void {
  for (auto it = env.bindings.begin(); it != env.bindings.end(); ++it) {
    auto &lptr = it->second;
    mark_as_reachable(lptr);
   }
  
  if (env.parent != nullptr)
    mark_as_reachable(*env.parent);
}