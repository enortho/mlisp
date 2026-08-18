#pragma once
#include <variant>
#include <string>
#include <memory>
#include <vector>

struct LispVal;

struct String {
  std::string s;
};

struct Symbol {
  std::string s;
};

struct Int {
  int n;
};

struct Nil {};
struct Cons {
  std::unique_ptr<LispVal> car;
  std::unique_ptr<LispVal> cdr;
};

struct Lambda {
  std::vector<std::string> parameters;
};

using LispValBase = std::variant<String, Symbol, Int, Nil, Cons, Lambda>;

struct LispVal : LispValBase {
  using LispValBase::variant;
  auto show() const -> std::string;
};
