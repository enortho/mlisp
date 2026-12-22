#include <gtest/gtest.h>
#include "lexer.h"

TEST(LexTest, Parenthesis) {
  auto res = lex("()");
  EXPECT_TRUE(res.has_value());
  auto tokens = res.value();
  EXPECT_EQ(tokens.size(), 2);
  EXPECT_EQ(tokens[0], Token(1, 0, LParen{}));
  EXPECT_EQ(tokens[1], Token(1, 1, RParen{}));

  res = lex("(((\n()");
  EXPECT_TRUE(res.has_value());
  tokens = res.value();
  EXPECT_EQ(tokens.size(), 5);
  EXPECT_EQ(tokens[0], Token(1, 0, LParen{}));
  EXPECT_EQ(tokens[1], Token(1, 1, LParen{}));
  EXPECT_EQ(tokens[2], Token(1, 2, LParen{}));
  EXPECT_EQ(tokens[3], Token(2, 0, LParen{}));
  EXPECT_EQ(tokens[4], Token(2, 1, RParen{}));
}


TEST(LexTest, Int) {
  auto res = lex("1\n 2");
  EXPECT_TRUE(res.has_value());
  auto tokens = res.value();
  EXPECT_EQ(tokens.size(), 2);
  EXPECT_EQ(tokens[0], Token(1, 0, IntL(1)));
  EXPECT_EQ(tokens[1], Token(2, 1, IntL(2)));
}


TEST(LexTest, Symbol) {
  auto res = lex("\n\nasdf  hi \n esme-2");
  EXPECT_TRUE(res.has_value());
  auto tokens = res.value();
  EXPECT_EQ(tokens.size(), 3);
  EXPECT_EQ(tokens[0], Token(3, 0, SymbolL("asdf")));
  EXPECT_EQ(tokens[1], Token(3, 6, SymbolL("hi")));
  EXPECT_EQ(tokens[2], Token(4, 1, SymbolL("esme-2")));
}

TEST(LexTest, IdentityLambda) {
  auto res = lex("(lambda (x) x)");
  EXPECT_TRUE(res.has_value());
  auto tokens = res.value();
  EXPECT_EQ(tokens.size(), 7);
  EXPECT_EQ(tokens[0], Token(1, 0, LParen{}));
  EXPECT_EQ(tokens[1], Token(1, 1, SymbolL("lambda")));
  EXPECT_EQ(tokens[2], Token(1, 8, LParen{}));
  EXPECT_EQ(tokens[3], Token(1, 9, SymbolL("x")));
  EXPECT_EQ(tokens[4], Token(1, 10, RParen{}));
  EXPECT_EQ(tokens[5], Token(1, 12, SymbolL("x")));
  EXPECT_EQ(tokens[6], Token(1, 13, RParen{}));
}



TEST(LexTest, String) {
  auto res = lex("\"hello!\"");
  EXPECT_TRUE(res.has_value());
  auto tokens = std::move(res.value());
  EXPECT_EQ(tokens.size(), 1);
  EXPECT_EQ(tokens[0], Token(StringL{"hello!"}));
}

TEST(LexTest, Quote) {
  auto res = lex("'");
  EXPECT_TRUE(res.has_value());
  auto tokens = std::move(res.value());
  EXPECT_EQ(tokens.size(), 1);
  EXPECT_EQ(tokens[0], Token{Quote{}});
}

TEST(LexTest, Unquote) {
  auto res = lex(",");
  EXPECT_TRUE(res.has_value());
  auto tokens = std::move(res.value());
  EXPECT_EQ(tokens.size(), 1);
  EXPECT_EQ(tokens[0], Token(1, 0, Unquote{}));
}

TEST(LexTest, UnquoteX) {
  auto res = lex(",x");
  EXPECT_TRUE(res.has_value());
  auto tokens = std::move(res.value());
  EXPECT_EQ(tokens.size(), 2);
  EXPECT_EQ(tokens[0], Token(1, 0, Unquote{}));
  EXPECT_EQ(tokens[1], Token(1, 1, SymbolL{"x"}));
}

TEST(LexTest, UnquoteSplice) {
  // had issue before where its parsed as , and @c
  auto res = lex(",@c");
  EXPECT_TRUE(res.has_value());
  auto tokens = std::move(res.value());
  EXPECT_EQ(tokens.size(), 2);
  EXPECT_EQ(tokens[0], Token(1, 0, UnquoteSplice{}));
  EXPECT_EQ(tokens[1], Token(1, 2, SymbolL{"c"}));
}

TEST(LexTest, Quasiquote) {
  auto res = lex("`");
  EXPECT_TRUE(res.has_value());
  auto tokens = std::move(res.value());
  EXPECT_EQ(tokens.size(), 1);
  EXPECT_EQ(tokens[0], Token{Quasiquote{}});
}

TEST(LexTest, EndInNewline) {
  auto res = lex("\n2\n");
  EXPECT_TRUE(res.has_value());
  auto tokens = std::move(res.value());
  EXPECT_EQ(tokens.size(), 1);
  EXPECT_EQ(tokens[0], Token(2,0,IntL{2}));

}

TEST(LexTest, ADotB) {
  auto res = lex("(a .\nb)");
  EXPECT_TRUE(res.has_value());
  auto tokens = std::move(res.value());
  EXPECT_EQ(tokens.size(), 5);
  EXPECT_EQ(tokens[0], Token(1,0,LParen{}));
  EXPECT_EQ(tokens[1], Token(1,1,SymbolL{"a"}));
  EXPECT_EQ(tokens[2], Token(1, 3, Period{}));
  EXPECT_EQ(tokens[3], Token(2,0, SymbolL{"b"}));
  EXPECT_EQ(tokens[4], Token(2,1,RParen{}));
}
