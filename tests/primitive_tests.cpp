#include <gtest/gtest.h>
#include "interpreter.h"
#include "eval_one.h"


TEST(Primitives, PlusOneOne) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "(+ 1 1)");
  const auto *num = std::get_if<Int>(&res);
  EXPECT_TRUE(num);
  EXPECT_EQ(num->n, 2);
}

TEST(Primitives, Plus) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "(+)");
  const auto *num = std::get_if<Int>(&res);
  EXPECT_TRUE(num);
  EXPECT_EQ(num->n, 0);
}

TEST(Primitives, PlusMinusOneOne) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "(+ -1 1)");
  const auto *num = std::get_if<Int>(&res);
  EXPECT_TRUE(num);
  EXPECT_EQ(num->n, 0);
}
