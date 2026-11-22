# BRF, the relocatable object format of the ND-100: a reader, a writer, and the converter
# from an nd100-as object file to BRF. Plain C99, nothing but the C library.
# Design: docs/be-nd100/design.md.

add_library(ndbrf STATIC
  brf.c
  aout2brf.c
  loadlog.c
)
target_include_directories(ndbrf PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# The object converter and the dump program.
add_executable(aout2brf main_aout2brf.c)
target_link_libraries(aout2brf PRIVATE ndbrf)
add_executable(brfdump main_brfdump.c)
target_link_libraries(brfdump PRIVATE ndbrf)

# Unit tests: against the real bytes of PLANC-100 F objects (tests/brf) and of the library.
add_executable(brf_unit_tests tests/test_brf.c)
target_link_libraries(brf_unit_tests PRIVATE ndbrf)
target_compile_definitions(brf_unit_tests PRIVATE
  BRF_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/tests/brf")
add_test(NAME brf_unit COMMAND brf_unit_tests)
