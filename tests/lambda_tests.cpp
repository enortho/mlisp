#include "eval_one.h"
#include <interpreter.h>
#include <gtest/gtest.h>


TEST(Lambda, LambdaADotBA) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "((lambda (a . b) a) 1 2 3 4 5)");
  EXPECT_EQ(res, Val{Int{1}});
}

TEST(Lambda, LambdaADotBB) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "((lambda (a . b) b) 1 2 3 4 5)");
  auto expected = eval_one(interpreter, "'(2 3 4 5)");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}

