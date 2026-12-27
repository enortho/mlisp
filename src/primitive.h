#pragma once
#include "val.h"
#include "cassert"

#include <span>
struct Env;


// a default set of functions built-in to the language
// written in cpp but act on lisp values and return a lisp value
// not fully clear to me right now if they should need the env or not
// - probably they don't need it because they dont capture any values
//   or modify any bindings, and i dont think they should ever need to
// - such a restriction would probably be helpful since then they are
//   guaranteed to be pure Val->Val transformations and can't do any funny business!

namespace Primitive {
  auto equal(std::span<const Val> args, Env &) -> Val;
  auto cons(std::span<const Val>, Env &) -> Val;
  auto car(std::span<const Val>, Env &) -> Val;
  auto cdr(std::span<const Val>, Env &) -> Val;
  auto or_(std::span<const Val>, Env &) -> Val;
  auto and_(std::span<const Val>, Env &) -> Val;
  auto plus(std::span<const Val>, Env &) -> Val;
  auto minus(std::span<const Val>, Env &) -> Val;
  auto print(std::span<const Val>, Env &) -> Val;
  auto consp(std::span<const Val>, Env &) -> Val;

  constexpr PrimitiveFn EqualDecl = PrimitiveFn("equal", Primitive::equal);
  constexpr PrimitiveFn ConsDecl = PrimitiveFn("cons", Primitive::cons);
  constexpr PrimitiveFn CarDecl = PrimitiveFn("car", Primitive::car);
  constexpr PrimitiveFn CdrDecl = PrimitiveFn("cdr", Primitive::cdr);
  constexpr PrimitiveFn PlusDecl = PrimitiveFn("+", Primitive::plus);
  constexpr PrimitiveFn MinusDecl = PrimitiveFn("-", Primitive::minus);
  constexpr PrimitiveFn PrintDecl = PrimitiveFn("print", Primitive::print);
  constexpr PrimitiveFn ConspDecl = PrimitiveFn("consp", Primitive::consp);

  constexpr std::array<PrimitiveFn, 8> primitives = 
    {EqualDecl, ConsDecl, CarDecl, CdrDecl, PlusDecl, MinusDecl, PrintDecl, ConspDecl};
};

