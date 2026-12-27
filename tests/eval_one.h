#pragma once
#include "interpreter.h"

auto eval_one(Interpreter &interpreter, std::string_view src) -> Val;
auto eval_equal(Interpreter &interpreter, std::string_view s1, std::string_view s2) -> void;
auto eval_equal(std::string_view s1, std::string_view s2) -> void;