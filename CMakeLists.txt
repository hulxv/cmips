cmake_minimum_required(VERSION 3.17)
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

# ---- tests ----------------------------------------------------------------
# cmake --build build --target check   builds everything and runs the tests
# ctest --test-dir build -L errors     runs only the error tests
# See tests/README.md.

if(DEFINED ENV{MARS})
    set(mars_default "$ENV{MARS}")
else()
    set(mars_default "${CMAKE_SOURCE_DIR}/Mars4_5.jar")
endif()
set(MARS_JAR "${mars_default}" CACHE FILEPATH "MARS jar used by the tests")
option(TESTS_REQUIRE_MARS "Fail the MARS checks instead of skipping them when MARS is missing" OFF)
option(TESTS_REQUIRE_QEMU "Fail the Linux checks instead of skipping them when qemu-mipsel or the mipsel-linux-gnu tools are missing" OFF)

add_executable(run_tests tests/run_tests.c)
add_dependencies(run_tests cmips)
target_compile_definitions(run_tests PRIVATE
    TESTS_DIR="${CMAKE_SOURCE_DIR}/tests"
    CMIPS_PATH="$<TARGET_FILE:cmips>")

enable_testing()
set(test_groups cli)
set(test_labels cli)
file(GLOB program_dirs LIST_DIRECTORIES true CONFIGURE_DEPENDS
     ${CMAKE_SOURCE_DIR}/tests/programs/*)
foreach(dir IN LISTS program_dirs)
    if(IS_DIRECTORY "${dir}")
        get_filename_component(name "${dir}" NAME)
        list(APPEND test_groups "programs/${name}")
        list(APPEND test_labels programs)
    endif()
endforeach()
file(GLOB error_files CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/errors/*.cm)
foreach(file IN LISTS error_files)
    get_filename_component(name "${file}" NAME_WE)
    list(APPEND test_groups "errors/${name}")
    list(APPEND test_labels errors)
endforeach()

if(TESTS_REQUIRE_MARS)
    set(require_mars 1)
else()
    set(require_mars 0)
endif()
if(TESTS_REQUIRE_QEMU)
    set(require_qemu 1)
else()
    set(require_qemu 0)
endif()
foreach(group label IN ZIP_LISTS test_groups test_labels)
    add_test(NAME ${group} COMMAND run_tests ${group})
    set_tests_properties(${group} PROPERTIES
        LABELS ${label}
        ENVIRONMENT "MARS=${MARS_JAR};REQUIRE_MARS=${require_mars};REQUIRE_QEMU=${require_qemu}")
endforeach()

add_custom_target(check
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
    DEPENDS cmips run_tests
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    USES_TERMINAL)
