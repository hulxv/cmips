cmake_minimum_required(VERSION 3.10)
project(ciscify_mips C)
set(CMAKE_C_STANDARD 99)
add_compile_options(-Wall -Wextra)

file(GLOB_RECURSE SOURCES src/*.c)
add_executable(cmips ${SOURCES})
target_include_directories(cmips PRIVATE src)

# Tests: Assembly-driven optimizer test suite and CLI dump utility.
enable_testing()

set(LIB_SOURCES ${SOURCES})
list(FILTER LIB_SOURCES EXCLUDE REGEX ".*/main\\.c$")

add_executable(test_optimizer tests/test_optimizer.c ${LIB_SOURCES})
target_include_directories(test_optimizer PRIVATE src)
target_compile_definitions(test_optimizer PRIVATE
    TEST_PROGRAMS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/programs")
add_test(NAME optimizer COMMAND test_optimizer)