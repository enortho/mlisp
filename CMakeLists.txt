cmake_minimum_required(VERSION 3.28)

option(DEBUG "Make a debug build with sanitizers" ON)

project(mlisp LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB SRC_FILES CONFIGURE_DEPENDS "src/*.cpp")

# library is all except main.cpp
set(LIB_SRC_FILES ${SRC_FILES})
list(REMOVE_ITEM LIB_SRC_FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")

if (DEBUG)
   add_compile_options(-fsanitize=address -fno-omit-frame-pointer -g -O0)
   add_link_options(-fsanitize=address)
endif()

add_library(mlisp_core STATIC ${LIB_SRC_FILES})  # mlisp core static library
target_compile_options(mlisp_core PRIVATE -Wall -Wextra )

# include lib/.... so that we can see them at compile time
target_include_directories(mlisp_core PRIVATE ${CMAKE_SOURCE_DIR}/lib)

# create mlisp executable
add_executable(mlisp src/main.cpp)
target_link_libraries(mlisp PRIVATE mlisp_core)
target_compile_options(mlisp PRIVATE -Wall -Wextra -Werror)




# TESTS WITH GTEST
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/releases/download/v1.18.0/googletest-1.18.0.tar.gz
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

file(GLOB TEST_FILES CONFIGURE_DEPENDS "tests/*.cpp")
add_executable(
  mlisp_test
  ${TEST_FILES}
)
target_link_libraries(
  mlisp_test
  PRIVATE
  mlisp_core
  GTest::gtest_main
)
target_include_directories(mlisp_test PRIVATE src)  # where to look for headers

include(GoogleTest)
gtest_discover_tests(mlisp_test)
