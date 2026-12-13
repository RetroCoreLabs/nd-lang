# planc-run: compile one PLANC program and run it (src/planc/run/planc_run.c, docs/TODO.md phase 2).
# Its default tools are the ones this build makes and finds; each can be given on its
# command line instead. No path is written into the source.
add_executable(planc_run planc_run.c)
target_link_libraries(planc_run PRIVATE ndbrf)
set_target_properties(planc_run PROPERTIES OUTPUT_NAME planc-run)
add_dependencies(planc_run planc_driver planc ndlink aout2brf)
target_compile_definitions(planc_run PRIVATE
  PLANC_RUN_PLANC="$<TARGET_FILE:planc_driver>"
  PLANC_RUN_CC="${CMAKE_C_COMPILER}"
  PLANC_RUN_RUNTIME_INCLUDE="${CMAKE_SOURCE_DIR}/src/planc/runtime"
  PLANC_RUN_RUNTIME_LIB="$<TARGET_FILE:planc>"
  PLANC_RUN_NDLINK="$<TARGET_FILE:ndlink>"
  PLANC_RUN_AOUT2BRF="$<TARGET_FILE:aout2brf>"
  PLANC_RUN_ND100_SCRIPT="${CMAKE_SOURCE_DIR}/tools/oracle/planc100-oracle.sh")

# The test: planc-run on probes whose real ND-500 output is in the repository, compared
# the way tests/host/e2e_host.c compares; and the targets that are not built are refused.
add_executable(planc_run_tests test_planc_run.c)
add_dependencies(planc_run_tests planc_run)
target_compile_definitions(planc_run_tests PRIVATE
  PLANC_RUN_EXE="$<TARGET_FILE:planc_run>"
  PLANC_RUN_PROBES="${CMAKE_SOURCE_DIR}/tests/oracle"
  PLANC_RUN_PROBES100="${CMAKE_SOURCE_DIR}/tests/oracle100"
  PLANC_RUN_LIVE="${CMAKE_SOURCE_DIR}/tests/run"
  PLANC_RUN_WORK="${CMAKE_CURRENT_BINARY_DIR}"
  PLANC_RUN_ND100_SCRIPT="${CMAKE_SOURCE_DIR}/tools/oracle/planc100-oracle.sh")
add_test(NAME planc_run COMMAND planc_run_tests)

# planc-run --on 500 on probes, under nd500x: it needs what e2e_nd500 needs (ND500X,
# SINTRAN_ROOT, NDLINK_PLANC_LIB, nd500-as); without it the test says NOT RUN (77, Skipped).
add_test(NAME planc_run_500 COMMAND planc_run_tests 500)
set_tests_properties(planc_run_500 PROPERTIES SKIP_RETURN_CODE 77)

# planc-run --on 100 on probes, under SINTRAN on nd100x: it needs what e2e_nd100 needs (ND100X,
# ND100_IMAGE, nd100-as, ndtool, bash); without it NOT RUN (77, Skipped). One boot per probe.
add_test(NAME planc_run_100 COMMAND planc_run_tests 100)
set_tests_properties(planc_run_100 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1200)

# planc-run --keep-machine (docs/TODO.md B5): HELLO and N100A on one SINTRAN that stays up, each
# output byte-equal to its fresh-boot output and to NAME.out; the second run does not boot; the
# machine is stopped at the end and the user's files on its pack are as before. Needs what
# planc_run_100 needs; without it NOT RUN (77, Skipped).
add_test(NAME planc_run_keep_100 COMMAND planc_run_tests 100keep)
set_tests_properties(planc_run_keep_100 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1200)

# planc-run --terminal: the program reads a line typed while it runs (tests/run/LIVE1.PLNC); the line
# is given only after the program's prompt has been shown. Needs what planc_run_500 / planc_run_100
# need; without it NOT RUN (77, Skipped).
add_test(NAME planc_run_terminal_500 COMMAND planc_run_tests 500terminal)
set_tests_properties(planc_run_terminal_500 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)
add_test(NAME planc_run_terminal_100 COMMAND planc_run_tests 100terminal)
set_tests_properties(planc_run_terminal_100 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1200)

# A PLANC program debugged on the ND-100 through the debug protocol (tests/nd100debug/
# planc_dap_test.js): planc-run --on 100 --debug PORT, a breakpoint on a source line, two
# steps, then the program's output. Needs node and what planc_run_100 needs; without them
# NOT RUN (77, Skipped).
find_program(NODE_EXECUTABLE node)
if(NODE_EXECUTABLE)
  add_test(NAME planc_dap_100
           COMMAND ${NODE_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/nd100debug/planc_dap_test.js
                   $<TARGET_FILE:planc_run> ${CMAKE_SOURCE_DIR}/tests/oracle100/N100A.PLNC
                   ${CMAKE_SOURCE_DIR}/tests/oracle100/N100A.out
                   ${CMAKE_CURRENT_BINARY_DIR}/planc_dap_100)
  set_tests_properties(planc_dap_100 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1200)
  # The parameters and locals of a routine in the Locals scope (planc_dap_locals_test.js, BE01,
  # its own port 4792 so it can run beside planc_dap_100)
  add_test(NAME planc_dap_locals_100
           COMMAND ${NODE_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/nd100debug/planc_dap_locals_test.js
                   $<TARGET_FILE:planc_run> ${CMAKE_SOURCE_DIR}/tests/oracle100/BE01.PLNC
                   ${CMAKE_SOURCE_DIR}/tests/oracle100/BE01.out
                   ${CMAKE_CURRENT_BINARY_DIR}/planc_dap_locals_100)
  set_tests_properties(planc_dap_locals_100 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1200)
  # A program of two units (MA1 + MA2): a breakpoint in the second unit, loaded behind the first
  # (planc_dap_units_test.js, port 4810: 4793 to 4803 are the views probes below)
  add_test(NAME planc_dap_units_100
           COMMAND ${NODE_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/nd100debug/planc_dap_units_test.js
                   $<TARGET_FILE:planc_run> ${CMAKE_SOURCE_DIR}/tests/oracle100/MA1.PLNC
                   ${CMAKE_SOURCE_DIR}/tests/oracle100/MA2.PLNC
                   ${CMAKE_SOURCE_DIR}/tests/oracle100/MA1.out
                   ${CMAKE_CURRENT_BINARY_DIR}/planc_dap_units_100)
  set_tests_properties(planc_dap_units_100 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1200
                       ENVIRONMENT "ND100_DEBUG_TEST_PORT=4810")
  # A PLANC program debugged on the ND-500 under nd500x (tests/nd500debug/planc_dap_test.js,
  # BE01, port 4593): needs what planc_run_500 needs; without it NOT RUN (77, Skipped).
  add_test(NAME planc_dap_500
           COMMAND ${NODE_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/nd500debug/planc_dap_test.js
                   $<TARGET_FILE:planc_run> ${CMAKE_SOURCE_DIR}/tests/oracle/be/BE01.PLNC
                   ${CMAKE_SOURCE_DIR}/tests/oracle/be/BE01.out
                   ${CMAKE_CURRENT_BINARY_DIR}/planc_dap_500)
  set_tests_properties(planc_dap_500 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 900)
  # Records, arrays of records, BYTES and the call chain on the ND-500
  # (tests/nd500debug/planc_dap_views_test.js; each probe on a port of its own, from 4594)
  set(_views500_port 4594)
  foreach(_probe BE35 BE14 DBR1 BE15 BE28 DBN1 DA3E DA3D)
    add_test(NAME planc_dap_views_${_probe}_500
             COMMAND ${NODE_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/nd500debug/planc_dap_views_test.js
                     ${_probe} $<TARGET_FILE:planc_run> ${CMAKE_SOURCE_DIR}/tests/oracle/be/${_probe}.PLNC
                     ${CMAKE_SOURCE_DIR}/tests/oracle/be/${_probe}.out
                     ${CMAKE_CURRENT_BINARY_DIR}/planc_dap_views_${_probe}_500)
    set_tests_properties(planc_dap_views_${_probe}_500 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 900
                         ENVIRONMENT "ND500_DEBUG_TEST_PORT=${_views500_port}")
    math(EXPR _views500_port "${_views500_port} + 1")
  endforeach()
  # Arrays, records and descriptors opened in the Locals and Globals scopes
  # (planc_dap_views_test.js; each probe on a port of its own, so they can run side by side)
  set(_views_port 4793)
  foreach(_probe DA3 BE14 DR3 DM1 LV3 DA10 PKN7 DRD10 DBV1 DBV2 RH01 DBK1 DA3D)
    add_test(NAME planc_dap_views_${_probe}_100
             COMMAND ${NODE_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/nd100debug/planc_dap_views_test.js
                     ${_probe} $<TARGET_FILE:planc_run> ${CMAKE_SOURCE_DIR}/tests/oracle100/${_probe}.PLNC
                     ${CMAKE_SOURCE_DIR}/tests/oracle100/${_probe}.out
                     ${CMAKE_CURRENT_BINARY_DIR}/planc_dap_views_${_probe}_100)
    set_tests_properties(planc_dap_views_${_probe}_100 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1200
                         ENVIRONMENT "ND100_DEBUG_TEST_PORT=${_views_port}")
    math(EXPR _views_port "${_views_port} + 1")
  endforeach()
endif()
# Every test above that starts nd100x waits for the ND-100 lane lock (/tmp/nd100-lane.lock,
# tools/oracle/planc100-oracle.sh: one emulator user at a time on this machine). ctest's TIMEOUT
# counts that wait too: with ctest -j3, three ND-100 tests started side by side and the ones at the
# back of the queue reached their limit while still waiting, before the emulator ever started
# (measured 2026-12-11, gate run: twelve debugger tests "never said attach now", each log ending in
# "waiting for the ND-100 lane lock"). The same RESOURCE_LOCK name makes ctest start them one after
# another, so each limit counts its own run only.
foreach(_nd100_test planc_run_100 planc_run_keep_100 planc_run_terminal_100 planc_dap_100
                    planc_dap_locals_100 planc_dap_units_100)
  if(TEST ${_nd100_test})
    set_property(TEST ${_nd100_test} APPEND PROPERTY RESOURCE_LOCK nd100_emulator)
  endif()
endforeach()
foreach(_probe DA3 BE14 DR3 DM1 LV3 DA10 PKN7 DRD10 DBV1 DBV2 RH01 DBK1 DA3D)
  if(TEST planc_dap_views_${_probe}_100)
    set_property(TEST planc_dap_views_${_probe}_100 APPEND PROPERTY RESOURCE_LOCK nd100_emulator)
  endif()
endforeach()
