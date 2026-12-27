#include "primitive.h"
#include "env.h"
#include "format"
#include <print>
#include <variant>

auto Primitive::equal(std::span<const Val> args, Env &env) -> Val {
  if (args.empty()) {
    return Val{Symbol{"t"}};
  }
  const Val &first = args.at(0);
  auto n = args.size();
  for (size_t i = 1; i < n; ++i) {
    if (!env.heap.value_equal(first, args[i])) {
      return Val::nil;
    }
  }
  return Val{Symbol{"t"}};
}

auto Primitive::cons(std::span<const Val> args, Env &env) -> Val {
  if (args.size() != 2) {
    throw std::runtime_error("cons requires 2 args!");
  }
  return Val{Cons {
    .car = env.heap.alloc(args.at(0)),
    .cdr = env.heap.alloc(args.at(1)),
  }};
}

auto Primitive::car(std::span<const Val> args, Env &env) -> Val {
  if(args.size() != 1) {
    throw std::runtime_error("car requires 1 arg");
  }
  const Val &should_be_cons = args.at(0);
  if (const Cons *cons = std::get_if<Cons>(&should_be_cons)) {
    return env.heap.deref(cons->car);
  }
  throw std::runtime_error(std::format("car requires a cons, got {}", env.heap.pprint(should_be_cons)));
}

auto Primitive::cdr(std::span<const Val> args, Env &env) -> Val {
  if (args.size() != 1) {
    throw std::runtime_error("cdr requires 1 arg");
  }
  const Val &should_be_cons = args.at(0);
  if (const Cons *cons = std::get_if<Cons>(&should_be_cons)) {
    return env.heap.deref(cons->cdr);
  }
  throw std::runtime_error(std::format("cdr requires a cons, got {}", env.heap.pprint(should_be_cons)));
}


auto Primitive::plus(std::span<const Val> args, Env &) -> Val {
  std::vector<Int> numbers;
  int sum = 0;
  for (const auto &arg : args) {
    if (const Int *i = std::get_if<Int>(&arg)) {
      sum += i->n;
    } else {
      throw std::runtime_error(std::format("+ requires number arguments"));
    }
  }
  return Val{Int{sum}};
}

auto Primitive::minus(std::span<const Val> args, Env &) -> Val {
  if (args.empty()) throw new std::runtime_error("- needs an argument");
  std::vector<Int> numbers;

  if (args.size() == 1) {
    if (const Int *num = std::get_if<Int>(&args[0])) {
      return Val{Int{-num->n}};
    }
    else {
      throw std::runtime_error("- requires number arguments");
    }
  }

  int difference = 0;
  for (int i = 0; const auto &arg : args) {
    if (const Int *num = std::get_if<Int>(&arg)) {
      if (i == 0) difference += num->n;
      else difference -= num->n;
    }
    else {
      throw std::runtime_error("- requires number arguments");
    }
    ++i;
  }

  return Val{Int{difference}};
}

auto Primitive::print(std::span<const Val> args, Env &e) -> Val {
  auto last_index = args.size() - 1;
  for (size_t i = 0; const auto &arg : args) {

    std::print("{}", e.heap.pprint(arg));
    if (i != last_index) {
      std::print(" ");
    }
    ++i;
  }
  std::println();
  return Val::nil;
}

auto Primitive::consp(std::span<const Val> args, Env&) -> Val {
  if (args.size() != 1) throw std::runtime_error("consp requires 1 arg");
  if (std::holds_alternative<Cons>(args[0])) {
    return Val{Symbol{"t"}};
  }
  return Val::nil;
}