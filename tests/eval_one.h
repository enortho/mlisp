#pragma once
#include "interpreter.h"

auto eval_one(Interpreter &interpreter, std::string_view src) -> Val;