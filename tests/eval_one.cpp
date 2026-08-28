#include "eval_one.h"
#include "parser.h"
#include <gtest/gtest.h>

auto eval_one(Interpreter &interpreter, std::string_view src) -> Val {
  auto res = lex_parse(src);
  EXPECT_TRUE(res.has_value());
  auto exprs = std::move(res.value());
  EXPECT_EQ(exprs.size(), 1);
  auto val = interpreter.read_in(exprs[0]);
  return interpreter.eval(val, interpreter.global_env);
}