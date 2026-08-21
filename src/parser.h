#pragma once
#include "expr.h"
#include "lexer.h"
#include <vector>
#include <expected>
#include <span>

auto parse(std::span<const Token> tokens)
    -> std::expected<std::vector<Expr>, std::string>;

auto lex_parse(std::string_view src)
    -> std::expected<std::vector<Expr>, std::string>;

