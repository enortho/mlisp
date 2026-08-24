#pragma once
#include "heap.h"
#include "val.h"
#include <map>
#include <string>

struct Env {
  Heap &heap;
  Env *parent;

  std::map<std::string, lptr, std::less<>> bindings;

  Env(Heap &);

  /** Find the nearest binding */
  auto lookup(const Symbol &label) -> Val;
  auto lookup_ref(const Symbol &label) -> lptr;
  /** Unconditionally push a new binding for the label */
  auto push(const Symbol &label, Val) -> lptr;
  /** Override the nearest binding for the label, or push if there is none */
  auto set(const Symbol &label, Val) -> lptr;

  /** Create a new environment with this as the parent */
  auto split() -> Env;

  /** Set reachable=false on vals in the heap unreachable by this environment */
  auto mark() -> void;
};