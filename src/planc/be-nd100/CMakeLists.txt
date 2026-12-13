# The ND-100 back end: intermediate form to assembly text for nd100-as
# (docs/be-nd100/design.md).
add_library(plancbe100 STATIC emit100.c)
target_include_directories(plancbe100 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../ir)
# The compiler driver writes ND-100 code with "--target 100".
target_link_libraries(planc_driver PRIVATE plancbe100)

# The whole way and the comparison with the real tool chain: planc --target 100, nd100-as,
# aout2brf, the real BRF-LINKER and library under nd100x; our object and program file
# against the real PLANC-100's (tests/nd100-golden). It needs the assembler, the emulator
# and a pack image, none of which are in this repository: set ND100X and ND100_IMAGE (and
# ND100_AS, NDTOOL if they are not on the PATH). Without them the program prints NOT RUN
# and exits with 77, which ctest shows as "Skipped" - not as passed.
add_executable(e2e_nd100 tests/e2e_nd100.c)
target_link_libraries(e2e_nd100 PRIVATE ndbrf)
add_dependencies(e2e_nd100 planc_driver aout2brf)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/e2e")
target_compile_definitions(e2e_nd100 PRIVATE
  E2E100_PLANCC="$<TARGET_FILE:planc_driver>"
  E2E100_AOUT2BRF="$<TARGET_FILE:aout2brf>"
  E2E100_PROBE_DIR="${CMAKE_SOURCE_DIR}/tests/oracle100"
  E2E100_CHAT_DIR="${CMAKE_SOURCE_DIR}/tests/corpus/ndinsight"
  E2E100_NDCHAT_DIR="${CMAKE_SOURCE_DIR}/tests/corpus/ndchat"
  E2E100_INCLUDE_DIR="${CMAKE_SOURCE_DIR}/tests/corpus/include"
  E2E100_GOLDEN_DIR="${CMAKE_SOURCE_DIR}/tests/nd100-golden"
  E2E100_SCRIPT="${CMAKE_SOURCE_DIR}/tools/oracle/planc100-oracle.sh"
  E2E100_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/e2e")
add_test(NAME e2e_nd100 COMMAND e2e_nd100)
set_tests_properties(e2e_nd100 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 7200
                     RESOURCE_LOCK nd100_emulator)  # one nd100x user at a time: src/planc/run/CMakeLists.txt
