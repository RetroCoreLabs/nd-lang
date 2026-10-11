# Build of the new PLANC compiler. Plain C99, no dependencies.
#
#   cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
#
cmake_minimum_required(VERSION 3.16)
project(new_planc C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4 /WX /D_CRT_SECURE_NO_WARNINGS)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# The front end: one library for the compiler driver, the linter and the language server.
add_library(plancfe STATIC
  src/fe/lexer.c
  src/fe/parse.c
  src/fe/support.c
)
target_include_directories(plancfe PUBLIC src/fe)

# Unit tests. One program, run by ctest.
enable_testing()
add_executable(planc_unit_tests
  tests/unit/test_main.c
  tests/unit/test_lexer.c
  tests/unit/test_lexer_oracle.c
  tests/unit/test_corpus.c
  tests/unit/test_parser_oracle.c
  tests/unit/test_files.c
  tests/unit/test_diag_text.c
  tests/unit/test_layout.c
)
target_link_libraries(planc_unit_tests PRIVATE plancfe)
# Where the checked-in test programs are. Passed in by the build so that no path is
# written into a source file.
target_compile_definitions(planc_unit_tests PRIVATE
  PLANC_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests")
add_test(NAME unit COMMAND planc_unit_tests)
