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

TEST(Lambda, LambdaNeedsNewEnvEachCall) {
  /* 
   * Had issue before where old bindings are added to the closure's env and made it constantly grow
   * and sometimes shadow new bindings
   */
  Interpreter interpreter;
  auto src = "(progn (define swap-until-stop (lambda (a b)"
                                     "(if (equal a 'stop)"
                                     "    (list a b)"
                                     "    (swap-until-stop b a))))"
                          "(swap-until-stop 'x 'stop))";
  auto res = eval_one(interpreter, src);
  auto expected = eval_one(interpreter, "'(stop x)");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}
