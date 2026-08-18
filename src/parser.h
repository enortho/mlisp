#pragma once
#include "lispval.h"
#include "lexer.h"
#include <vector>
#include <expected>

auto parse(const std::vector<Token> &tokenss) -> std::expected<std::vector<LispVal>, std::string>;
