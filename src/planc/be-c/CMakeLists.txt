# The host back end: intermediate form to plain C99 (docs/host/design.md).
add_library(plancbec STATIC emit_c.c)
target_include_directories(plancbec PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../ir)
# The compiler driver writes C with "--emit c".
target_link_libraries(planc_driver PRIVATE plancbec)
# The unit tests of the #line lines (tests/unit/test_be_c.c).
target_link_libraries(planc_unit_tests PRIVATE plancbec)
