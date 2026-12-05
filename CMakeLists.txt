cmake_minimum_required(VERSION 3.10)
project(ciscify_mips VERSION 0.1.0 LANGUAGES C)
set(CMAKE_C_STANDARD 99)
add_compile_options(-Wall -Wextra)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.c)
add_executable(cmips ${SOURCES})
target_include_directories(cmips PRIVATE src)

# The built-in templates/ and rt/ folders are found from here.
target_compile_definitions(cmips PRIVATE
    CISCIFY_VERSION="${PROJECT_VERSION}"
    CISCIFY_ROOT="${CMAKE_SOURCE_DIR}")
