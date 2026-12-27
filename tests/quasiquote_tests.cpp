#include <gtest/gtest.h>
#include "eval_one.h"


TEST(Quasiquote, A) {
  eval_equal("`a", "'a");
}

TEST(Quasiquote, ListA) {
  eval_equal("`(a)", "(list 'a)");
}

TEST(Quasiquote, List123List45) {
  eval_equal("`(1 2 3 ,@(list 4 5))", "`(1 2 3 4 5)");
}

TEST(Quasiquote, List1Plus113List45) {
  eval_equal("`(1 ,(+ 1 1) 3 ,@(list 4 5))", "`(1 2 3 4 5)");
}