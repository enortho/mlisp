#include "stdlib_lisp.h"
#include <string_view>


constexpr char bytes[] = {
#embed "../lib/std.lisp"
};

std::string_view std_lib_src() {
  return {bytes, sizeof(bytes)};
} 