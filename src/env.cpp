#include "env.h"

Env::Env(Heap &heap) : heap{heap}, parent{nullptr} {}

auto Env::lookup(const Symbol &label) -> Val {
  auto it = bindings.find(label.s);
  if (it != bindings.end()) {
    return heap.deref(it->second);
  }

  if (parent) {
    return parent->lookup(label);
  }
  
  return Val{Nil{}};
}

auto Env::lookup_ref(const Symbol &label) -> lptr {
  auto it = bindings.find(label.s);
  if (it != bindings.end()) {
    return it->second;
  }
  if (parent) {
    return parent->lookup_ref(label);
  }
  return lptr::null;
}

auto Env::push(const Symbol &label, Val v) -> lptr {
  lptr ptr = heap.alloc(v);
  bindings.insert_or_assign(label.s, ptr);
  return ptr;
}

auto Env::set(const Symbol &label, Val v) -> lptr {
  auto it = bindings.find(label.s);
  if (it != bindings.end()) {
    lptr ptr = heap.alloc(v);
    it->second = ptr;
    return ptr;
  }
  if (parent != nullptr) {
    return parent->set(label, v);
  }
  return push(label, v);
}


auto Env::split() -> Env {
  auto new_env = Env(heap);
  new_env.parent = this;
  return new_env;
}

auto Env::mark() -> void {

}