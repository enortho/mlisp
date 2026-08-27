#pragma once
#include <memory>
#include <string>
#include <variant>
#include <vector>
#include "lptr.h"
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
  bool operator==(const Closure &) const { return false; }
};

using ValBase = std::variant<String, Symbol, Int, Nil, Cons, Closure>;

void PrintTo(const Val &val, std::ostream *os);

struct Val : ValBase {
  using ValBase::variant;
  const static Val nil;
  bool reachable{false};
  bool operator==(const Val &) const = default;
  auto show() const -> std::string;
  auto is_nil() const -> bool;
};
