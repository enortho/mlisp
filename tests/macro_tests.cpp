#include <gtest/gtest.h>
#include "eval_one.h"


TEST(Macro, IncrementTwice) {
  Interpreter interpreter;

  /* like (defmacro dotwice (thing) `(progn ,thing ,thing)) 
   *  - side effects should run twice
   */
  auto src = 
    "(progn (define count 0)\n"
       "(define increment (lambda () (set count (+ 1 count))))\n"
       "(define dotwice (mlambda (thing) (cons 'progn (cons thing (cons thing ())))))\n"
       "(dotwice (increment))\n"
       "count)\n";
  auto res = eval_one(interpreter, src);
  EXPECT_EQ(res, Val{Int{2}});
}

TEST(Macro, IncrementTwiceTwice) {
  Interpreter interpreter;

  /* like (defmacro dotwice (thing) `(progn ,thing ,thing)) 
   *  - side effects should run twice
   */
  auto src = 
    "(progn (define count 0)\n"
       "(define increment (lambda () (set count (+ 1 count))))\n"
       "(define dotwice (mlambda (thing) (cons 'progn (cons thing (cons thing ())))))\n"
       "(dotwice (dotwice (dotwice (increment))))\n"
       "count)\n";
  auto res = eval_one(interpreter, src);
  EXPECT_EQ(res, Val{Int{8}});
}

TEST(Macro, MacroADotA) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "((mlambda (a . b) a) 1 2 3)");
  auto expected = eval_one(interpreter, "1");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}

TEST(Macro, MacroADotBA) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "((mlambda (a . b) b) 1 + 2 3)");
  auto expected = eval_one(interpreter, "5");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}

TEST(Macro, QuoteFoo) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "((mlambda (x) (list 'quote x)) foo)");
  auto expected = eval_one(interpreter, "'foo");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}

TEST(Macro, QuoteAB) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "((mlambda (x y) (list 'quote y)) a b)");
  auto expected = eval_one(interpreter, "'b");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}

TEST(Macro, QuoteXR123) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "((mlambda (x . r) (list 'quote r)) 1 2 3)");
  auto expected = eval_one(interpreter, "'(2 3)");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}

TEST(Macro, QuoteXYR123) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "((mlambda (x y . r) (list 'quote r)) 1 2 3)");
  auto expected = eval_one(interpreter, "'(3)");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}

TEST(Macro, DefunAddIgnoreRest) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "(progn (defun addignore (a b . c) (+ a b)) (addignore 1 2 3 4 5))");
  auto expected = eval_one(interpreter, "3");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}

TEST(Macro, DefunAddIgnore12) {
  Interpreter interpreter;
  auto res = eval_one(interpreter, "(progn (defun addignore (a b . c) (+ a b)) (addignore 1 2))");
  auto expected = eval_one(interpreter, "3");
  EXPECT_TRUE(interpreter.heap.value_equal(res, expected));
}