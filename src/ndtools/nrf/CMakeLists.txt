# ndnrf - the NRF library: the format (nrf.h), the one reader (nrf_read_group) and the one
# writer (nrfout.h) of ND-500 object files. Plain C99, nothing but the C library, and no
# linker or compiler code, so that any program can link it.
add_library(ndnrf STATIC
  nrf.c
  nrfout.c
)
target_include_directories(ndnrf PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Unit tests of the library alone.
add_executable(ndnrf_unit_tests tests/test_nrfout.c)
target_link_libraries(ndnrf_unit_tests PRIVATE ndnrf)
add_test(NAME ndnrf_unit COMMAND ndnrf_unit_tests)
