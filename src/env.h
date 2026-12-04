#pragma once
#include "heap.h"
#include "val.h"
#include <map>
#include <memory>
#include <string>

struct Env {
  // count how many there are globally, for debugging
  static int TOTAL_COUNT; 
  Heap &heap; // borrow it from the interpreter! not sure if this will bite me later
  std::shared_ptr<Env> parent;

  std::map<std::string, lptr, std::less<>> bindings;

  Env(Heap &);
  ~Env();

  /** Find the nearest binding */
  auto lookup(const Symbol &label) -> Val;
  auto lookup_ref(const Symbol &label) -> lptr;
  auto is_bound(const Symbol &label) -> bool;
  /** Unconditionally push a new binding for the label */
  auto push(const Symbol &label, Val) -> lptr;
  /** Override the nearest binding for the label, or push if there is none */
  auto set(const Symbol &label, Val) -> lptr;
};