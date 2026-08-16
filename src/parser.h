#pragma once
#include "lispval.h"
#include "lexer.h"
#include <vector>

auto parse(const std::vector<Lexeme> &lexmes) -> std::vector<LispVal>;
