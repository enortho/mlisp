#pragma once
#include <memory>
#include <string>
#include <variant>
#include <vector>
#include "lptr.h"
#include <span>
struct Val;

struct String {
  std::string s;
  bool operator==(const String &) const = default;
};

struct Symbol {
  std::string s;
  bool operator==(const Symbol &) const = default;
};

struct Int {
  int n;
  bool operator==(const Int &) const = default;
};

struct Nil {
  bool operator==(const Nil &) const = default;
};

struct Cons {
  lptr car{lptr::null}, cdr{lptr::null};
  bool operator==(const Cons &) const = default;
};

struct Env;
struct Closure {
  std::shared_ptr<Env> env;
  std::vector<Symbol> parameters;
  lptr body;

  auto arity() const -> int { return parameters.size(); }
  bool operator==(const Closure &other) const { return this==&other; }
};
struct Macro {
  std::shared_ptr<Env> env;
  std::vector<Symbol> parameters;
  lptr body;
  auto arity() const -> int { return parameters.size(); }
  bool operator==(const Macro &other) const { return this==&other; }
};

using PrimitiveImpl = Val (*)(std::span<const Val> args, Env &);
struct PrimitiveFn {
  std::string debug_name;
  PrimitiveImpl handler;
  bool operator==(const PrimitiveFn &other) const { return debug_name==other.debug_name; }
};

using ValBase = std::variant<String, Symbol, Int, Nil, Cons, Closure, PrimitiveFn, Macro>;

void PrintTo(const Val &val, std::ostream *os);

struct Val : ValBase {
  using ValBase::variant;
  const static Val nil;
  bool reachable{false};
  bool operator==(const Val &) const = default;
  auto show() const -> std::string;
  auto is_nil() const -> bool;
};

struct Heap;
auto vector_from_cons(const Val &cons, const Heap &heap) -> std::vector<Val>;