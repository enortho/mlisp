#include "eval_one.h"
#include "interpreter.h"
#include "parser.h"
#include <gtest/gtest.h>

auto eval_one(Interpreter &interpreter, std::string_view src) -> Val {
  auto res = lex_parse(src);
  EXPECT_TRUE(res.has_value());
  auto exprs = std::move(res.value());
  EXPECT_EQ(exprs.size(), 1);
  auto val = interpreter.read_in(exprs[0]);
  return interpreter.eval(val, interpreter.global_env);
}

auto eval_equal(Interpreter &interpreter, std::string_view s1, std::string_view s2) -> void {
  auto maybe_expr1 = lex_parse(s1);
  EXPECT_TRUE(maybe_expr1.has_value());
  auto expr1 = std::move(maybe_expr1.value());
  Val v1 = Val::nil;
  for (const auto &expr : expr1) {
    v1 = interpreter.eval(expr);
  }

  auto maybe_expr2 = lex_parse(s1);
  EXPECT_TRUE(maybe_expr1.has_value());
  auto expr2 = std::move(maybe_expr1.value());
  Val v2 = Val::nil;
  for (const auto &expr : expr1) {
    v2 = interpreter.eval(expr);
  }

  EXPECT_TRUE(interpreter.heap.value_equal(v1, v2));
}

auto eval_equal(std::string_view s1, std::string_view s2) -> void {
  Interpreter interpreter;
  eval_equal(interpreter, s1, s2);
}