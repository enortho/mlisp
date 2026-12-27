#include <gtest/gtest.h>
#include <lexer.h>
#include <memory>
#include <parser.h>
#include <expr.h>

TEST(Parser, One) {
  auto res = lex_parse("(1)");
  EXPECT_TRUE(res.has_value());
  auto singleton = std::move(res.value());
  EXPECT_EQ(singleton.size(), 1);
  EXPECT_EQ(singleton[0], exprlist(IntE(1)));
}

TEST(Parser, BunchaNumbers) {
  auto res = lex_parse("1 2 3 4");
  EXPECT_TRUE(res.has_value());
  auto vals = std::move(res.value());
  EXPECT_EQ(vals.size(), 4);
  EXPECT_EQ(vals[0], IntE(1));
  EXPECT_EQ(vals[1], IntE(2));
  EXPECT_EQ(vals[2], IntE(3));
  EXPECT_EQ(vals[3], IntE(4));
}

TEST(Parser, EmptyList) {
  auto res = lex_parse("()");
  EXPECT_TRUE(res.has_value());
  auto nil = std::move(res.value());
  EXPECT_EQ(nil.size(), 1);
  EXPECT_EQ(nil[0], Expr(NilE()));
}

TEST(Parser, LambdaExpr) {
  auto res = lex_parse("(lambda (x) (+ x 1 2))");
  EXPECT_TRUE(res.has_value());
  auto val = std::move(res.value());
  EXPECT_EQ(val.size(), 1);
  EXPECT_EQ(val[0], exprlist(SymbolE("lambda"), exprlist(SymbolE("x")), exprlist(SymbolE("+"), SymbolE("x"), IntE(1), IntE(2))));
}

TEST(Parser, String) {
  auto res = lex_parse("\"this is my string!\"");
  EXPECT_TRUE(res.has_value());
  auto val = std::move(res.value());
  EXPECT_EQ(val.size(), 1);
  EXPECT_EQ(val[0], Expr{StringE{"this is my string!"}});
}

TEST(Parser, QuoteSymbol) {
  auto res = lex_parse("'hello");
  EXPECT_TRUE(res.has_value());
  auto val = std::move(res.value());
  EXPECT_EQ(val.size(), 1);
  EXPECT_EQ(val[0], exprlist(SymbolE{"quote"}, SymbolE{"hello"}));
}

TEST(Parser, QuoteInt) {
  auto res = lex_parse("'-423");
  EXPECT_TRUE(res.has_value());
  auto val = std::move(res.value());
  EXPECT_EQ(val.size(), 1);
  EXPECT_EQ(val[0], exprlist(SymbolE{"quote"}, IntE{-423}));
}

TEST(Parser, Unquote) {
  auto res = lex_parse(",hello");
  EXPECT_TRUE(res.has_value());
  auto val = std::move(res.value());
  EXPECT_EQ(val.size(), 1);
  EXPECT_EQ(val[0], exprlist(SymbolE{"unquote"}, SymbolE{"hello"}));
}

TEST(Parser, Quasiquote) {
  auto res = lex_parse("`(1 2 3)");
  EXPECT_TRUE(res.has_value());
  auto val = std::move(res.value());
  EXPECT_EQ(val.size(), 1);
  EXPECT_EQ(val[0], exprlist(SymbolE{"quasiquote"}, exprlist(IntE{1}, IntE{2}, IntE{3})));
}

TEST(Parser, QuasiquoteProgn) {
  auto res = lex_parse("`(progn a ,b ,@c)");
  EXPECT_TRUE(res.has_value());
  auto val = std::move(res.value());
  EXPECT_EQ(val.size(), 1);
  EXPECT_EQ(val[0], exprlist(SymbolE{"quasiquote"}, 
    exprlist(
      SymbolE{"progn"}, 
      SymbolE{"a"}, 
      exprlist(SymbolE{"unquote"}, SymbolE{"b"}),
      exprlist(SymbolE{"unquotesplice"}, SymbolE{"c"}))));
}

TEST(Parser, ADotB) {
  auto res = lex_parse("(a . b)");
  EXPECT_TRUE(res.has_value());
  auto val = std::move(res.value());
  EXPECT_EQ(val.size(), 1);
  EXPECT_EQ(val[0], Expr{ConsE(
    std::make_unique<Expr>(SymbolE{"a"}), 
    std::make_unique<Expr>(SymbolE{"b"})
  )});
}