#pragma once
#include <string>
#include <variant>
#include "expr.h"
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

using ValBase = std::variant<String, Symbol, Int, Nil, Cons>;

void PrintTo(const Val &val, std::ostream *os);

struct Val : ValBase {
  using ValBase::variant;
  const static Val nil;
  bool reachable{false};
  bool operator==(const Val &) const = default;
  auto show() const -> std::string;
  auto is_nil() const -> bool;
};
