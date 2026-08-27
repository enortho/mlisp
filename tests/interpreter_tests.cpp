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
  return interpreter.eval(val, interpreter.global_env);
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
  auto evald_rhs = eval_one(interpreter, "(cons 1 (cons 2 (cons 3 ())))");
  EXPECT_TRUE(interpreter.val_equal(evald_lhs, evald_rhs));
}

TEST(Interpreter, ConsNilNil) {
  Interpreter interpreter;
  auto evald_lhs = eval_one(interpreter, "(cons () ())");
  auto allocd_nil = interpreter.heap.alloc(Val::nil);
  auto rhs = Val{Cons{allocd_nil,allocd_nil}};
  EXPECT_TRUE(interpreter.val_equal(evald_lhs, rhs));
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

TEST(Interpreter, SetHi3) {
  Interpreter interpreter;
  auto lhs = eval_one(interpreter, "(progn (set hi 3) hi)");
  auto rhs = Val{Int{3}};
  EXPECT_EQ(lhs, rhs);
}

TEST(Interpreter, SetHiHello) {
  Interpreter interpreter;
  auto lhs = eval_one(interpreter, "(set hi (quote hello))");
  auto rhs = Val{Symbol{"hello"}};
  EXPECT_EQ(lhs, rhs);
}

TEST(Interpreter, LazyTrueIf) {
  Interpreter interpreter;
  auto src = 
    "(progn (set hi 2)"
           "(if 1 hi (set hi 28)))";
  auto lhs = eval_one(interpreter, src);
  EXPECT_EQ(lhs, Val{Int{2}});
}

TEST(Interpreter, LazyFalseIf) {
  Interpreter interpreter;
  auto src =
    "(progn (set hi 2)"
           "(if () (set hi 19) hi))";
  auto lhs = eval_one(interpreter, src);
  EXPECT_EQ(lhs, Val{Int{2}});
}

TEST(Interpreter, SetIf) {
  Interpreter interpreter;
  auto src = 
    "(progn (set hi 3)"
           "(set hi (if (equal hi 3) (quote isthree) (quote isntthree)))"
           "hi)";
  auto lhs = eval_one(interpreter, src);
  EXPECT_EQ(lhs, Val{Symbol{"isthree"}});
}

TEST(Closure, MkLambaNilNil) {
  Interpreter interpreter;
  auto val = eval_one(interpreter, "(lambda () ())");
  const Closure *closure = std::get_if<Closure>(&val);
  EXPECT_TRUE(closure);
  std::vector<Symbol> params{};
  EXPECT_EQ(closure->parameters, params);
  EXPECT_EQ(interpreter.heap.deref(closure->body), Val::nil);
}

TEST(Closure, CallLambaNilNil) {
  Interpreter interpreter;
  auto val = eval_one(interpreter, "((lambda () ()))");
  EXPECT_EQ(val, Val::nil);
}

TEST(Closure, CallLambdaNil1) {
  Interpreter interpreter;
  auto val = eval_one(interpreter, "((lambda () 1))");
  EXPECT_EQ(val, Val{Int{1}});
}

TEST(Closure, CallIdentity1) {
  Interpreter interpreter;
  auto val = eval_one(interpreter, "((lambda (x) x) 1)");
  EXPECT_EQ(val, Val{Int{1}});
}

TEST(Closure, CallLambdaDoACar) {
  Interpreter interpreter;
  auto val = eval_one(interpreter, "((lambda (thing) (car thing)) (cons (quote hi) \"hi\"))");
  EXPECT_EQ(val, Val{Symbol{"hi"}});
}

TEST(Closure, Counter) {
  Interpreter interpreter;
  auto src =
    "(progn (set mkcounter (lambda () ((lambda (count) (lambda () (set count (cons 1 count)))) 0)))"
           "(set counter (mkcounter))"
           "(counter)"
           "(counter))";
  auto val = eval_one(interpreter, src);
  auto rhs = eval_one(interpreter, "(cons 1 (cons 1 0))");
  EXPECT_TRUE(interpreter.val_equal(val, rhs));
}

TEST(Closure, Counter2) {
  Interpreter interpreter;
  auto src =
    "(progn (set mkcounter (lambda () ((lambda (count) (lambda () (set count (cons 1 count)))) 0)))"
           "(set counter (mkcounter))"
           "(counter)"
           "(counter)"
           "(set counter (mkcounter))"
           "(counter)"
           "(counter))";
  auto val = eval_one(interpreter, src);
  auto rhs = eval_one(interpreter, "(cons 1(cons 1 0))");
  EXPECT_TRUE(interpreter.val_equal(val, rhs));
}

TEST(Closure, ConsCounterWithDecrement) {
  Interpreter interpreter;
  auto src =
    "(progn (set mkcons-of-fns (lambda () ((lambda (count) (cons (lambda () (set count (cons 1 count))) (lambda () (set count (cdr count))))) ())))"
           "(set cons-of-fns (mkcons-of-fns))"
           "(set increment (car cons-of-fns))"
           "(set decrement (cdr cons-of-fns))"
           "(cons (increment) (cons (increment) (cons (decrement) (cons (decrement) ())))))";
  auto val = eval_one(interpreter, src);
  auto answer =
    "(progn (set zero ())"
           "(set one (quote (1)))"
           "(set two (quote (1 1)))"
           "(cons one (cons two (cons one (cons zero ())))))";
  auto rhs = eval_one(interpreter, answer);
  EXPECT_TRUE(interpreter.val_equal(val, rhs));
}

TEST(Closure, ClosureAccessGlobalState) {
  Interpreter interpreter;
  auto src =
    "(progn (set action (quote +))"
           "(set mkcounter (lambda () ((lambda (count) (lambda () (if (equal action (quote +)) (set count (cons 1 count)) (if (equal action (quote -)) (set count (cdr count)) ())))) ())))"
           "(set counter (mkcounter))"
           "(set a (counter))"
           "(set b (counter))"
           "(set action (quote -))"
           "(set c (counter))"
           "(cons a (cons b (cons c ()))))";
  auto lhs = eval_one(interpreter, src);
  auto answer = 
    "(progn (set zero ()) (set one (quote (1))) (set two (quote (1 1)))"
           "(cons one (cons two (cons one ()))))";
  auto rhs = eval_one(interpreter, answer);
  EXPECT_TRUE(interpreter.val_equal(lhs, rhs));
}

TEST(Closure, ClosureIgnoreGlobalState) {
  Interpreter interpreter;
  auto src =
    "(progn " // action is not set -> accessing it in the lambda gives nil, which is no-op
           "(set mkcounter (lambda () ((lambda (count) (lambda () (if (equal action (quote +)) (set count (cons 1 count)) (if (equal action (quote -)) (set count (cdr count)) ())))) ())))"
           "(set counter (mkcounter))"
           "(set a (counter))"
           "(set b (counter))"
           "(set action (quote +))"
           "(set c (counter))"
           "(cons a (cons b (cons c ()))))";
  auto lhs = eval_one(interpreter, src);
  auto answer = 
    "(progn (set zero ()) (set one (quote (1))) (set two (quote (1 1)))"
           "(cons () (cons () (cons () ()))))";
  auto rhs = eval_one(interpreter, answer);
  EXPECT_TRUE(interpreter.val_equal(lhs, rhs));
}