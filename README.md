# MLisp - My Lisp
This is a little lisp that I'm making to learn about interpreters.

## Building
This uses C++26 and CMake, along with GTest for testing.
CMake handles the full build so make sure you have a new-ish version.

To build, run the following:
```bash
cmake -B build && cmake --build build
```
This should build the executable and fetch the testing framework and build the tests.

Then, you can find the executable at `./build/mlisp` and the test executable at `./build/mlisp_test`.


