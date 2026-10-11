# Tests of the host path: unit tests of the runtime library, and the gate - every probe
# compiled to C, built with the C compiler CMake found, run, and compared with what the
# real PLANC-500 program printed.
add_executable(host_unit_tests test_runtime.c)
target_link_libraries(host_unit_tests PRIVATE planc)
add_test(NAME host_unit COMMAND host_unit_tests)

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
