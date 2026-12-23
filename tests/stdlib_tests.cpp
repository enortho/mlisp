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

TEST(Stdlib,  LengthNil) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "(length nil)");
  auto expected = eval_one(interpreter, "0");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}

TEST(Stdlib,  Length12345) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "(length '(1 2 3 4 5))");
  auto expected = eval_one(interpreter, "5");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}

TEST(Stdlib,  FilterEq0) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "(filter (lambda (x) (equal x 0)) '(1 2 0 3 0 4 5 0))");
  auto expected = eval_one(interpreter, "'(0 0 0)");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}

TEST(Stdlib, Append12345) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "(append '(1 2 3) '(4 5))");
  auto expected = eval_one(interpreter, "'(1 2 3 4 5)");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}