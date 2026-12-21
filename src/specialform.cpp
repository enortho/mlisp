#include "specialform.h"
#include <format>
#include <ranges>
#include <cassert>
#include "env.h"

using std::shared_ptr;

auto SpecialForm::is_variadic() const -> bool {
  return max_args == std::nullopt;
}

auto SpecialForm::matches(const Symbol &symbol) const -> bool {
  return symbol.s == name;
}

auto SpecialForm::transform(const std::span<const Val> sf_args, const shared_ptr<Env> &env, std::function<Val(Val)> evaluate) const -> Val {
  if (sf_args.size() < static_cast<size_t>(min_args)) throw std::runtime_error(format("{} needs at least {} args", name, min_args));
  if (!is_variadic() && sf_args.size() > static_cast<size_t>(max_args.value())) throw std::runtime_error(format("{} needs at most {} args", name, max_args.value()));
  return handler(sf_args, env, evaluate);
}

auto SpecialForm::min_arg_err() const -> std::string {
  return std::format("{} needs at least {} args", name, min_args);
}

auto SpecialForm::max_arg_err() const -> std::string {
  return std::format("{} needs at most {} args", name, max_args.value());
}

auto sf_if(const std::span<const Val> args, const shared_ptr<Env> &, std::function<Val(Val)> evaluate) -> Val {
  assert(args.size() == 3);
  const Val &condition = args.at(0);
  auto evald_condition = evaluate(condition);
  if (evald_condition.is_nil()) {
    return evaluate(args.at(2));
  }
  return evaluate(args.at(1));
}

auto sf_progn(const std::span<const Val> args, const shared_ptr<Env> &, std::function<Val(Val)> evaluate) -> Val {
  Val return_value = Val::nil;
  for (const auto &val : args) {
    return_value = evaluate(val);
  }
  return return_value;
}

auto sf_quote(const std::span<const Val> args, const shared_ptr<Env> &, std::function<Val(Val)>) -> Val {
  assert(args.size() == 1);
  return args.at(0);
}

auto sf_lambda(const std::span<const Val> args, const shared_ptr<Env> &env, std::function<Val(Val)>) -> Val {
  const Val &original_parameter_list = args.at(0);
  Val parameter_list_head = args.at(0);
  std::vector<Symbol> params;
  // convert parameter list to a bunch of symbols (they all need to be symbols!)
  while (const Cons *current = std::get_if<Cons>(&parameter_list_head)) {
    const Val &should_be_symbol = env->heap.deref(current->car);
    if (const Symbol *argument_symbol = std::get_if<Symbol>(&should_be_symbol)) {
      params.push_back(*argument_symbol);
      parameter_list_head = env->heap.deref(current->cdr);
    } else {
      throw std::runtime_error(std::format("lambda arguments must all be symbols, got {}", env->heap.pprint(original_parameter_list)));
    }
  }

  if (!std::holds_alternative<Nil>(parameter_list_head)) {
    throw std::runtime_error(std::format("lambda arguments must all be symbols, got {}", env->heap.pprint(original_parameter_list)));
  }
  // (lambda (a b c d) (launch-nukes) (+ a b c d))
  //         ^ args[0]  ^ args[1]      ^ args[2]
  // args 1.. are the body of the function!
  Val body = Val{Nil{}};  
  // build up the body by prepending to it (iterate in reverse!!)
  // drop 1 so that args[0] (the parameter list) is not included
  auto backwards_body_forms = args | std::views::drop(1) | std::views::reverse;
  for (const Val &arg : backwards_body_forms) {
    lptr allocated_current_body = env->heap.alloc(body);
    body = Val{Cons{.car = env->heap.alloc(arg), .cdr = allocated_current_body }};
  }
  // wrap them up in a progn! hope nobody shadows that progn name!!!
  body = Cons{.car = env->heap.alloc(Symbol{"progn"}), .cdr = env->heap.alloc(body)};
  lptr body_ptr = env->heap.alloc(body);

  std::shared_ptr<Env> new_env = std::make_shared<Env>(env->heap);
  new_env->parent = env;

  return Val{Closure {
    .env = new_env,
    .parameters = std::move(params),
    .body = body_ptr,
  }};
}

auto sf_mlambda(const std::span<const Val> args, const shared_ptr<Env> &env, std::function<Val(Val)>) -> Val {
  assert(args.size() >= 2);
  const Val original_parameter_list = args.at(0);
  Val parameter_list_head = args.at(0);
  std::vector<Symbol> params;
  // convert parameter list to a bunch of symbols (they all need to be symbols!)
  while (const Cons *current = std::get_if<Cons>(&parameter_list_head)) {
    const Val &should_be_symbol = env->heap.deref(current->car);
    if (const Symbol *argument_symbol = std::get_if<Symbol>(&should_be_symbol)) {
      params.push_back(*argument_symbol);
      parameter_list_head = env->heap.deref(current->cdr);
    } else {
      throw std::runtime_error(std::format("mlambda arguments must all be symbols, got {}", env->heap.pprint(original_parameter_list)));
    }
  }

  if (!std::holds_alternative<Nil>(parameter_list_head)) {
    throw std::runtime_error(std::format("mlambda arguments must all be symbols, got {}", env->heap.pprint(original_parameter_list)));
  }

  // (mlambda (a b c d) (launch-nukes) (+ a b c d))
  //          ^ args[0]  ^ args[1]      ^ args[2]
  // args 1.. are the body of the function!
  Val body = Val{Nil{}};  
  // build up the body by prepending to it (iterate in reverse!!)
  // drop 1 so that args[0] (the parameter list) is not included
  auto backwards_body_forms = args | std::views::drop(1) | std::views::reverse;
  for (const Val &arg : backwards_body_forms) {
    lptr allocated_current_body = env->heap.alloc(body);
    body = Val{Cons{.car = env->heap.alloc(arg), .cdr = allocated_current_body }};
  }
  // wrap them up in a progn! hope nobody shadows that progn name!!!
  body = Cons{.car = env->heap.alloc(Symbol{"progn"}), .cdr = env->heap.alloc(body)};
  lptr body_ptr = env->heap.alloc(body);

  std::shared_ptr<Env> new_env = std::make_shared<Env>(env->heap);
  new_env->parent = env;

  return Val { Macro {
    .env = new_env,
    .parameters = std::move(params),
    .body = body_ptr
  }};
}

auto sf_set(const std::span<const Val> args, const shared_ptr<Env> &env, std::function<Val(Val)> evaluate) -> Val {
  // (set label value)
  assert(args.size() == 2);
  Val should_be_symbol = args.at(0);
  if (const Symbol *sym = std::get_if<Symbol>(&should_be_symbol)) {
    if (!env->is_bound(*sym)) {
      throw std::runtime_error(std::format("{} is not bound yet. Call define first.", sym->s));
    }
    Val thing = evaluate(args.at(1));
    env->set(*sym, thing); // copy the thing!!! it goes in env and also is returned
    return thing;
  }
  throw std::runtime_error(std::format("set requires a symbol, got {} instead", env->heap.pprint(should_be_symbol)));
}

auto sf_define(const std::span<const Val> args, const shared_ptr<Env> &env, std::function<Val(Val)> evaluate) -> Val {
  assert(args.size() == 2);
  const Val &should_be_symbol = args.at(0);
  if (const auto *label = std::get_if<Symbol>(&should_be_symbol)) {
    if (env->is_bound(*label)) {
      throw std::runtime_error(std::format("{} is already bound. Use set instead.", label->s));
    }
    auto &&evald = evaluate(args.at(1));
    env->set(*label, evald);
    return evald;
  }
  throw std::runtime_error(std::format("define requires a symbol, got {} instead", env->heap.pprint(should_be_symbol)));
}

auto sf_or(const std::span<const Val> args, const shared_ptr<Env> &, std::function<Val(Val)> evaluate) -> Val {
  for (const auto &arg : args) {
    const auto &&evald_arg = evaluate(arg);
    if (!evald_arg.is_nil()) {
      return evald_arg;
    }
  }  
  return Val::nil;
}

auto sf_and(const std::span<const Val> args, const shared_ptr<Env> &, std::function<Val(Val)> evaluate) -> Val {
  Val last_evaluated_thing = Val{Symbol{"t"}};
  for (const auto &arg : args) {
    last_evaluated_thing = evaluate(arg);
    if (last_evaluated_thing.is_nil()) return Val::nil;
  }
  return last_evaluated_thing;
}

namespace SpecialForms {
  const SpecialForm If = SpecialForm {
    .name = "if",
    .min_args = 3,
    .max_args = 3,
    .handler = sf_if
  };
  const SpecialForm Progn = SpecialForm {
    .name = "progn",
    .min_args = 0,
    .max_args = std::nullopt,
    .handler = sf_progn
  };
  const SpecialForm Quote = SpecialForm {
    .name = "quote",
    .min_args = 1,
    .max_args = 1,
    .handler = sf_quote
  };
  const SpecialForm Lambda = SpecialForm {
    .name = "lambda",
    .min_args = 2,
    .max_args = std::nullopt,
    .handler = sf_lambda,
  };
  const SpecialForm MacroLambda = SpecialForm {
    .name = "mlambda",
    .min_args = 2,
    .max_args = std::nullopt,
    .handler = sf_mlambda,
  };
  const SpecialForm Set = SpecialForm {
    .name = "set",
    .min_args = 2,
    .max_args = std::nullopt,
    .handler = sf_set
  };
  const SpecialForm Define = SpecialForm {
    .name = "define",
    .min_args = 2,
    .max_args = 2,
    .handler = sf_define,
  };
  const auto Or = SpecialForm {
    .name = "or",
    .min_args = 0,
    .max_args = std::nullopt,
    .handler = sf_or,
  };

  const auto And = SpecialForm {
    .name = "and",
    .min_args = 0,
    .max_args = std::nullopt,
    .handler = sf_and,
  };

  std::array<SpecialForm, SPECIAL_FORM_COUNT> All = {If, Progn, Quote, Lambda, Set, Define, Or, And, MacroLambda};
};
