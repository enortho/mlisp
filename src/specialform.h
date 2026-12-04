#pragma once
#include "val.h"
#include <array>
#include <functional>
#include <memory>
#include <string>
#include <span>
#include <optional>

struct SpecialForm;
using SpecialFormHandler = Val (*)(const std::span<const Val> &args, const std::shared_ptr<Env> &, std::function<Val(Val)> evaluate);
//using SpecialFormHandler = std::function<Val(const std::span<Val> &args, Env &, std::function<Val(Val)> evaluate)>;
struct SpecialForm {
  std::string name;
  int min_args;
  std::optional<int> max_args;  // -1 for variadic
  SpecialFormHandler handler;

  auto is_variadic() const -> bool;
  auto matches(const Symbol &) const -> bool;
  auto min_arg_err() const -> std::string;
  auto max_arg_err() const -> std::string;

  auto transform(const std::span<const Val> &sf_args, const std::shared_ptr<Env> &env, std::function<Val(Val)> evaluate) const -> Val;
};


namespace SpecialForms {
  constexpr size_t SPECIAL_FORM_COUNT = 6;
  extern std::array<SpecialForm, SPECIAL_FORM_COUNT> All;
}
