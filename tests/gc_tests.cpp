#include <gtest/gtest.h>
#include "interpreter.h"
#include "eval_one.h"

TEST(GC, Int) {
  Interpreter interpreter;
  auto initial = interpreter.heap.used_slots();
  auto _ = eval_one(interpreter, "1");
  interpreter.gc();
  auto after = interpreter.heap.used_slots();
  EXPECT_EQ(initial, after);
}

TEST(GC, String) {
  Interpreter interpreter;
  auto initial = interpreter.heap.used_slots();
  auto _ = eval_one(interpreter, "\"hi!!!\"");
  interpreter.gc();
  auto after = interpreter.heap.used_slots();
  EXPECT_EQ(initial, after);
}

TEST(GC, QuoteSymbol) {
  Interpreter interpreter;
  auto initial = interpreter.heap.used_slots();
  auto _ = eval_one(interpreter, "(quote hi!!!)");
  interpreter.gc();
  auto after = interpreter.heap.used_slots();
  EXPECT_EQ(initial, after);
}

TEST(GC, Cons111) {
  Interpreter interpreter;
  auto initial = interpreter.heap.used_slots();
  auto _ = eval_one(interpreter, "(cons 1 (cons 1 1))");
  interpreter.gc();
  auto after = interpreter.heap.used_slots();
  EXPECT_EQ(initial, after);
}

TEST(GC, Lambda) {
  Interpreter interpreter;
  auto initial = interpreter.heap.used_slots();
  auto _ = eval_one(interpreter, "(lambda () (quote aaaaa))");
  interpreter.gc();
  auto after = interpreter.heap.used_slots();
  EXPECT_EQ(initial, after);
}

TEST(GC, Clobber1) {
  Interpreter interpreter;
  auto initial = interpreter.heap.used_slots();
  // had issue before when gc was over eager and hi would "ttt"
  auto val = eval_one(interpreter, "(progn (define hi 1) (cons \"ttt\" 2) hi)");
  interpreter.gc();
  auto after = interpreter.heap.used_slots();
  EXPECT_EQ(initial + 1, after);
  EXPECT_EQ(val, Val{Int{1}});
}