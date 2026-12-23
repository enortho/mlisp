#pragma once
#include <memory>
#include <string>
#include <variant>
#include <vector>
#include "lptr.h"
#include <span>
#include <assert.h>
#include <optional>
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

struct CallableBase {
  std::shared_ptr<Env> env;
  std::vector<Symbol> parameters;
  lptr body;
  bool is_variadic{};
  auto min_params() const -> size_t {
    auto psize = parameters.size();
    // only param is rest param
    if (is_variadic) {
      assert(psize > 0); // should be true since all the rest params bind to the one arg
      return psize - 1;
    }
    return psize;
  }
  auto max_params() const -> std::optional<size_t> {
    if (is_variadic) return std::nullopt;
    return parameters.size();
  }
  bool operator==(const CallableBase &other) const { return this==&other; }
};

struct Closure {
  CallableBase base;
  bool operator==(const Closure &) const = default;
};
struct Macro {
  CallableBase base;
  bool operator==(const Macro &) const = default;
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