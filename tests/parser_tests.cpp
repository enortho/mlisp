#include <gtest/gtest.h>
#include <lexer.h>
#include <parser.h>

TEST(Parser, One) {
  auto res = lex_parse("(1 2 3 4 5)");
  EXPECT_TRUE(res.has_value());
  auto singleton = std::move(res.value());
  EXPECT_EQ(singleton.size(), 1);

}
