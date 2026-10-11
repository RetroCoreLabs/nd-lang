# ndlink - a host linker for SINTRAN ND-500 programs: NRF object files in, a :DOM out.
# Plain C99, nothing but the C library. Design: docs/ndlink-design.md.

# Everything but main() is a library, so that the unit tests can call it.
add_library(ndlinklib STATIC
  nrf.c
  link.c
  dom.c
)
target_include_directories(ndlinklib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(ndlink main.c)
target_link_libraries(ndlink PRIVATE ndlinklib)

# Unit tests: one program, run by ctest in two parts.
add_executable(ndlink_unit_tests
  tests/test_main.c
  tests/test_nrf.c
  tests/test_link.c
  tests/test_dom.c
  tests/test_oracle.c
)
target_link_libraries(ndlink_unit_tests PRIVATE ndlinklib)
# Where the checked-in test files are. Passed in by the build so that no path is written
# into a source file.
target_compile_definitions(ndlink_unit_tests PRIVATE
  NDLINK_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/tests/ndlink")

# Part 1: everything that needs only files in this repository.
add_test(NAME ndlink_unit COMMAND ndlink_unit_tests)

# Part 2: links against the real PLANC library, which is not in this repository.
# Set NDLINK_PLANC_LIB to the path of PLANC-LIB.NRF before running ctest. Without it the
# program prints why it did nothing and exits with 77, which ctest shows as "Skipped" -
# not as passed.
add_test(NAME ndlink_oracle COMMAND ndlink_unit_tests --oracle)
set_tests_properties(ndlink_oracle PROPERTIES SKIP_RETURN_CODE 77)
