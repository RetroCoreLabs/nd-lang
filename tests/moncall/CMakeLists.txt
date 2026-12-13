# The monitor-call tests of sintranx src/docs/plan-moncall-tests.md. The probes (nd500/, nd100/) are made by
# tools/moncall/gen-probes.py from the YAML calling: blocks of ndmonlib and the hand-written cases
# (cases/); the goldens (golden/) are what SINTRAN III printed, saved by tools/moncall/save-goldens.sh.
# POSIX only: the runners are shell scripts.
if(NOT WIN32)
  # The probes on disk are the ones the generator writes from today's YAML and cases.
  add_test(NAME moncall_gen
           COMMAND python3 ${CMAKE_SOURCE_DIR}/tools/moncall/gen-probes.py --check)

  # Lane 4, the PC: our planc to C, libplanc with ndmonlib. Needs nothing outside the repository;
  # it fails, never skips.
  add_test(NAME moncall_host
           COMMAND bash ${CMAKE_SOURCE_DIR}/tools/moncall/run-host.sh
                   $<TARGET_FILE:planc_driver> ${CMAKE_C_COMPILER}
                   ${CMAKE_SOURCE_DIR}/src/planc/runtime $<TARGET_FILE:planc>
                   ${CMAKE_CURRENT_BINARY_DIR}/host)
  set_tests_properties(moncall_host PROPERTIES TIMEOUT 600)

  # Lane 3a, nd500x --monitor with the real PLANC-500 G and ND Linker B01. Needs ND500X and
  # SINTRAN_ROOT; without them NOT RUN (exit 77, "Skipped"), never passed.
  add_test(NAME moncall_nd500
           COMMAND bash ${CMAKE_SOURCE_DIR}/tools/moncall/run-nd500.sh
                   ${CMAKE_CURRENT_BINARY_DIR}/nd500)
  set_tests_properties(moncall_nd500 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)

  # Lane 3b, nd100x --shell: the ND-100 probes assembled by our MAC, run with no SINTRAN, the
  # monitor calls answered by ndmonlib. Needs ND100X; without it NOT RUN (exit 77, "Skipped").
  add_test(NAME moncall_nd100
           COMMAND bash ${CMAKE_SOURCE_DIR}/tools/moncall/run-nd100.sh
                   $<TARGET_FILE:mac> ${CMAKE_CURRENT_BINARY_DIR}/nd100)
  set_tests_properties(moncall_nd100 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)
endif()
