# Tests of the host path: unit tests of the runtime library, and the gate - every probe
# compiled to C, built with the C compiler CMake found, run, and compared with what the
# real PLANC-500 program printed.
add_executable(host_unit_tests test_runtime.c)
target_link_libraries(host_unit_tests PRIVATE planc)
add_test(NAME host_unit COMMAND host_unit_tests)

# Unit tests of the monitor call binding (runtime/planc_mon_ndmon.c). A program of its
# own, because it starts and stops the monitor library and leaves stopped calls with
# longjmp; its ctest name starts with host_unit so that "-R host_unit" runs both. It
# reads two headers of ndmonlib to count the handlers and to point the SINTRAN root at
# a directory of the build tree.
add_executable(host_mon_tests test_mon_binding.c)
target_link_libraries(host_mon_tests PRIVATE planc)
target_include_directories(host_mon_tests PRIVATE ${CMAKE_SOURCE_DIR}/external/ndmonlib/include)
target_compile_definitions(host_mon_tests PRIVATE
  MON_TEST_ROOT="${CMAKE_CURRENT_BINARY_DIR}/mon_test_root")
add_test(NAME host_unit_mon COMMAND host_mon_tests)

add_executable(e2e_host e2e_host.c)
add_dependencies(e2e_host plancc planc)
# Everything the test needs is passed in by the build: no environment variable, and no
# path written into a source file.
target_compile_definitions(e2e_host PRIVATE
  E2E_PLANCC="$<TARGET_FILE:plancc>"
  E2E_CC="${CMAKE_C_COMPILER}"
  E2E_CFLAGS="${CMAKE_C_FLAGS}"
  E2E_RUNTIME_INCLUDE="${CMAKE_SOURCE_DIR}/runtime"
  E2E_RUNTIME_LIB="$<TARGET_FILE:planc>"
  E2E_PROBE_DIR="${CMAKE_SOURCE_DIR}/tests/oracle"
  E2E_HOST_PROBE_DIR="${CMAKE_SOURCE_DIR}/tests/host/probes"
  E2E_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME e2e_host COMMAND e2e_host)

# Unit tests of the monitor call routines MON1 ... MN120 (runtime/planc_monlib.c). Its
# ctest name starts with host_unit so that "-R host_unit" runs it with the other two.
add_executable(host_monlib_tests test_monlib.c)
target_link_libraries(host_monlib_tests PRIVATE planc)
target_include_directories(host_monlib_tests PRIVATE ${CMAKE_SOURCE_DIR}/external/ndmonlib/include)
target_compile_definitions(host_monlib_tests PRIVATE
  MON_TEST_ROOT="${CMAKE_CURRENT_BINARY_DIR}/monlib_test_root")
add_test(NAME host_unit_monlib COMMAND host_monlib_tests)

# Unit tests of the host handlers 36B, 66B, 214B, 267B, 307B (runtime/planc_monx.c): they
# link the object itself, as a chat program does.
add_executable(host_monx_tests test_monx.c $<TARGET_OBJECTS:planc_monx>)
target_link_libraries(host_monx_tests PRIVATE planc)
target_include_directories(host_monx_tests PRIVATE ${CMAKE_SOURCE_DIR}/external/ndmonlib/include)
add_test(NAME host_unit_monx COMMAND host_monx_tests)
