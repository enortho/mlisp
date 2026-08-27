# MLisp - My Lisp
This is a little Lisp-1 language that I'm making to learn about interpreters. The goal is to have a small core that bootstraps a more full toy-but-still-kinda-useful language. Ideally it would be cool to be able to write some simple command-line programs and maybe call some C libraries. 

## Goals
- Primitive forms (`if`, `progn`, `set`, `lambda` with lexical closures, `cons`, etc...)
- Macros (non-hygenic)
- Garbage Collection
- A standard library
  - Read/write files, string manipulation, list manipulation, create "typed" structures, etc
- Runtime typechecking
- Documentation

## Non-goals
- Runtime efficiency
  - Efficient data structures
- Namespaces
- Debuggability

## Maybe-goals?
- Dynamic dispatch similar to CL's `defmethod`
- A bytecode compiler would be cool
- Embedding the interpreter within other programs

# Building
This uses C++26 and CMake, along with GTest for testing.
CMake handles the full build so make sure you have a new-ish version.

To build in a folder called `build`, run the following:
```bash
cmake -B build && cmake --build build
```
This should build the executable and fetch the testing framework and build the tests.

Then, you can find the executable at `./build/mlisp` and the test executable at `./build/mlisp_test`.



# Todo
- Garbage Collection
- Cleanup evaluation code (make it more modular, easier to parse & add new special forms)
- Quotes (both ' and `) and dot (.) syntax for specifying literals
  - maybe `list` needs to be a special form for this
- Macros
  - Probably need a `gensym` to help with defining these
- NativeClosure / a way to more easily bind my C++ functions to labels
  - maybe this exposes some of the interpreter internals to the runtime (ie manually trigger or disable the GC)
- CFFI / a way to load + call dlls
- Read/load in other mlisp files (maybe this is a special form or just a NativeClosure or a CFFI)
- Better error handling
  - get rid of try/catch in interpreter
  - lexer/parser has some asserts for unhandled cases that should be more graceful
- Allow multiline inputs for the REPL
- Rest parameters (maybe `(lambda (a b . rest) ..))` is the syntax for that)
- Allow multiple forms to be in a `lambda` body (maybe wrap them in an implicit `progn`)

