#include "interpreter.h"
#include "parser.h"
#include "expr.h"
#include <gtest/gtest.h>

auto eval_one(Interpreter &interpreter, std::string_view src) -> Val {
  auto res = lex_parse(src);
  EXPECT_TRUE(res.has_value());
  auto exprs = std::move(res.value());
  EXPECT_EQ(exprs.size(), 1);
  auto val = interpreter.read_in(exprs[0]);
  return interpreter.eval(val);
}

TEST(Interpreter, EqualOneOne) {
  Interpreter interpreter;
  auto evald = eval_one(interpreter, "(equal 1 1)");
  EXPECT_EQ(evald, Val{Symbol{"t"}});
}

TEST(Interpreter, EqualOneHi) {
  Interpreter interpreter;
  auto evald = eval_one(interpreter, "(equal 1 \"hi\")");
  EXPECT_EQ(evald, Val{Nil{}});
}

TEST(Interpreter, QuoteHi) {
  Interpreter interpreter;
  auto evald = eval_one(interpreter, "(quote hi)");
  EXPECT_EQ(evald, Val{Symbol{"hi"}});
}

TEST(Interpreter, IfStrTOneTwo) {
  Interpreter interpreter;
  auto evald = eval_one(interpreter, "(if \"t\" 1 2)");
  EXPECT_EQ(evald, Val{Int{1}});
}

TEST(Interpreter, IfTOneTwo) {
  Interpreter interpreter;
  auto evald = eval_one(interpreter, "(if (quote t) 1 2)");
  EXPECT_EQ(evald, Val{Int{1}});
}

TEST(Interpreter, IfQuoteZeroHiTwo) {
  Interpreter interpreter;
  auto evald = eval_one(interpreter, "(if (quote 0) (quote hi) 2)");
  EXPECT_EQ(evald, Val{Symbol{"hi"}});
}

TEST(Interpreter, IfNilOneTwo) {
  Interpreter interpreter;
  auto evald = eval_one(interpreter, "(if () 1 2)");
  EXPECT_EQ(evald, Val{Int{2}});
}

TEST(Interpreter, Quote123) {
  Interpreter interpreter;
  auto evald_lhs = eval_one(interpreter, "(quote (1 2 3))");
  
  auto evald_rhs = interpreter.eval(exprlist(IntE{1}, IntE{2}, IntE{3}));
  EXPECT_TRUE(interpreter.val_equal(evald_lhs, evald_rhs));
}

TEST(Interpreter, ConsNilNil) {
  Interpreter interpreter;
  auto evald_lhs = eval_one(interpreter, "(cons () ())");
  auto evald_rhs = interpreter.eval(exprlist(NilE{}));
  EXPECT_TRUE(interpreter.val_equal(evald_lhs, evald_rhs));
}

TEST(Interpreter, ReadInString) {
  Interpreter interpreter;
  auto val = eval_one(interpreter, "\"ello\"");
  EXPECT_EQ(val, Val{String{"ello"}});

}

TEST(Interpreter, ReadInProgn) {
  Interpreter interpreter;
  auto res = lex_parse("(progn)");
  EXPECT_TRUE(res.has_value());
  auto exprs = std::move(res.value());
  EXPECT_EQ(exprs.size(), 1);
  auto lhs = interpreter.read_in(exprs[0]);
  auto erhs = exprlist(SymbolE{"progn"});
  auto rhs = interpreter.read_in(erhs);
  EXPECT_TRUE(interpreter.val_equal(lhs, rhs));
}

TEST(Interpreter, Progn) {
  Interpreter interpreter;
  auto val = eval_one(interpreter, "(progn)");
  EXPECT_EQ(val, Val::nil);
}

TEST(Interpreter, PrognStr) {
  Interpreter interpreter;
  auto val = eval_one(interpreter, "(progn \"ello\")");
  EXPECT_EQ(val, Val{String{"ello"}});
}

TEST(Interpreter, Progn123) {
  Interpreter interpreter;
  auto evald_lhs = eval_one(interpreter, "(progn 1 2 3)");
  auto rhs = Val{Int{3}};
  EXPECT_EQ(evald_lhs, rhs);
}

TEST(Interpreter, CarConsab) {
  Interpreter interpreter;
  auto lhs = eval_one(interpreter, "(car (cons (quote a) (quote b)))");
  auto rhs = Val{Symbol{"a"}};
  EXPECT_EQ(lhs, rhs);
}

TEST(Interpreter, CdrConsab) {
  Interpreter interpreter;
  auto lhs = eval_one(interpreter, "(cdr (cons (quote a) (quote b)))");
  auto rhs = Val{Symbol{"b"}};
  EXPECT_EQ(lhs, rhs);
}