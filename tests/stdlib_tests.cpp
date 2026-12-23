#include "eval_one.h"
#include <interpreter.h>
#include <gtest/gtest.h>

TEST(Stdlib, NilNilL) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "(equal nil ())");
  auto expected = eval_one(interpreter, "t");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}
TEST(Stdlib,  MapPlusOne12345) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "(map (lambda (x) (+ x 1)) '(1 2 3 4 5))");
  auto expected = eval_one(interpreter, "'(2 3 4 5 6)");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}