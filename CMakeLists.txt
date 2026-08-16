cmake_minimum_required(VERSION 3.28)

project(mlisp LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB SRC_FILES CONFIGURE_DEPENDS "src/*.cpp")

add_executable(mlisp ${SRC_FILES})

target_compile_options(mlisp PRIVATE -Wall -Wextra -Werror)
