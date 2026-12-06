#include <gtest/gtest.h>
#include "eval_one.h"

TEST(SpecialForm, OrLazy) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, 
    "(progn (define x 10)"
    "       (or (quote a) (progn (set x 2)"
    "                             ()))"
    "       x)");
  EXPECT_EQ(res, Val{Int{10}});
}

TEST(SpecialForm, AndLazy) {
  Interpreter interpreter;
  auto res = eval_one(interpreter,
    "(progn (define x (quote hi))"
      "(and () (progn (set x 2) (quote aaa)))"
      "x)");
  EXPECT_EQ(res, Val{Symbol{"hi"}});
}