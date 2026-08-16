#pragma once
#include <variant>
#include <string>
#include <memory>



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

struct LispVal : std::variant<String, Symbol, Int, Nil, Cons> {
  using variant::variant;
  auto show() const -> std::string;
};
