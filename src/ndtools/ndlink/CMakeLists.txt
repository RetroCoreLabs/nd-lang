# ndlink - a host linker for SINTRAN ND-500 programs: NRF object files and objects from
# the nd500-as assembler in, a :DOM out.
# Plain C99, nothing but the C library. Design: docs/ndlink-design.md.

# Everything but main() is a library, so that the unit tests can call it.
add_library(ndlinklib STATIC
  aout.c
  srcmap.c
  aorder.c
  emitnrf.c
  nrfdump.c
  link.c
  linkinfo.c
  dom.c
  prog.c
)
target_include_directories(ndlinklib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# The NRF format, reader and writer: the shared library src/ndtools/nrf.
target_link_libraries(ndlinklib PUBLIC ndnrf)
# The BRF format of the ND-100 (src/ndtools/brf), for the :PROG linker prog.c.
target_link_libraries(ndlinklib PUBLIC ndbrf)

add_executable(ndlink main.c)
target_link_libraries(ndlink PRIVATE ndlinklib)

# Unit tests: one program, run by ctest in two parts.
add_executable(ndlink_unit_tests
  tests/test_main.c
  tests/test_nrf.c
  tests/test_link.c
  tests/test_aout.c
  tests/test_emit.c
  tests/test_dom.c
  tests/test_linkinfo.c
  tests/test_lists.c
  tests/test_oracle.c
  tests/test_nrfdump.c
)
target_link_libraries(ndlink_unit_tests PRIVATE ndlinklib)
# Where the checked-in test files are. Passed in by the build so that no path is written
# into a source file.
target_compile_definitions(ndlink_unit_tests PRIVATE
  NDLINK_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/tests/ndlink"
  NDLINK_REAL_OBJECT_DIR="${CMAKE_SOURCE_DIR}/tests/bytes/golden")

# Part 1: everything that needs only files in this repository.
add_test(NAME ndlink_unit COMMAND ndlink_unit_tests)

# The list of undefined entries for names of 16 to 70 letters, against the text the real
# linker printed (tests/ndlink/long-names.cmake).
add_test(NAME ndlink_long_names
  COMMAND ${CMAKE_COMMAND}
    -DNDLINK=$<TARGET_FILE:ndlink>
    -DORDER=${CMAKE_SOURCE_DIR}/tests/ndlink/order
    -DOUT=${CMAKE_CURRENT_BINARY_DIR}
    -P ${CMAKE_SOURCE_DIR}/tests/ndlink/long-names.cmake)

# Part 2: links the real compiler's objects against the real PLANC library, which is not in
# this repository, and compares each WHOLE domain file with the one the real ND Linker
# wrote (tests/ndlink/TRAP2.DOM, LEX46.DOM, and the 205 packed domains of
# tests/ndlink/whole). Set NDLINK_PLANC_LIB to the path of PLANC-LIB.NRF before running
# ctest, and NDLINK_MON_LIB to MON-CALL-LIB-A00.NRF for the probes with MONITOR_CALL.
# Without the first the program prints why it did nothing, without the second which probes
# it left out; both times it exits with 77, which ctest shows as "Skipped" - not as passed.
add_test(NAME ndlink_oracle COMMAND ndlink_unit_tests --oracle)
set_tests_properties(ndlink_oracle PROPERTIES SKIP_RETURN_CODE 77)

# The whole way: planc, nd500-as, ndlink, a run under the nd500x emulator, and the text
# the program prints compared with what the real compiler's program printed.
# It needs the assembler, the emulator and the real PLANC library, none of which are in
# this repository: set NDLINK_PLANC_LIB, ND500X and SINTRAN_ROOT (and ND500_AS if nd500-as
# is not on the PATH) before running ctest. Without them the program prints NOT RUN and
# exits with 77, which ctest shows as "Skipped" - not as passed.
# The paths below are those of this build; they are passed in so that none is written
# into a source file.
add_executable(e2e_nd500 tests/e2e_nd500.c)
add_dependencies(e2e_nd500 planc_driver ndlink)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/e2e")
target_compile_definitions(e2e_nd500 PRIVATE
  E2E_PLANCC="$<TARGET_FILE:planc_driver>"
  E2E_NDLINK="$<TARGET_FILE:ndlink>"
  E2E_PROBE_DIR="${CMAKE_SOURCE_DIR}/tests/oracle"
  E2E_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/e2e")
add_test(NAME e2e_nd500 COMMAND e2e_nd500)
set_tests_properties(e2e_nd500 PROPERTIES SKIP_RETURN_CODE 77)

# The same five steps for the programs of the tutorial (tests/tutorial/MANIFEST): the same
# source file in its tutorial mode (E2E_TUTORIAL), which reads the list of programs from
# the MANIFEST and the programs that do not pass yet from tests/tutorial/OPEN - each with
# its BUGS.md entry; one that fails without a line there fails the test, and one with a
# line that passes fails it too. It needs what e2e_nd500 needs, and NDLINK_MON_LIB for the
# programs that use MONITOR_CALL.
add_executable(tutorial_nd500 tests/e2e_nd500.c)
add_dependencies(tutorial_nd500 planc_driver ndlink)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/e2e_tutorial")
target_compile_definitions(tutorial_nd500 PRIVATE
  E2E_TUTORIAL=1
  E2E_PLANCC="$<TARGET_FILE:planc_driver>"
  E2E_NDLINK="$<TARGET_FILE:ndlink>"
  E2E_PROBE_DIR="${CMAKE_SOURCE_DIR}/tests/tutorial"
  E2E_NAMES_DIR="${CMAKE_SOURCE_DIR}/tests/oracle/be"
  E2E_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/e2e_tutorial")
add_test(NAME tutorial_nd500 COMMAND tutorial_nd500)
set_tests_properties(tutorial_nd500 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)

# The chat client and the chat server of the corpus (tests/corpus/ndinsight): compiled by
# planc, assembled by nd500-as, linked by ndlink against the real libraries with no
# undefined name, and the header of each domain compared with the header the real ND Linker
# wrote for the same program (tests/ndlink/chat; docs/chat/status.md).
# The libraries are real Norsk Data files and are not in this repository: set
# NDLINK_PLANC_LIB, NDLINK_MON_LIB, NDLINK_XMP_LIB, NDLINK_SCREEN_LIB and NDLINK_VTM_LIB
# (and ND500_AS if nd500-as is not on the PATH); the top of tests/e2e_chat.c says which file
# each one names. A program whose libraries are not all given is reported NOT RUN and the
# program exits with 77, which ctest shows as "Skipped" - not as passed.
add_executable(ndlink_chat tests/e2e_chat.c)
add_dependencies(ndlink_chat planc_driver ndlink)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/chat")
target_compile_definitions(ndlink_chat PRIVATE
  CHAT_PLANCC="$<TARGET_FILE:planc_driver>"
  CHAT_NDLINK="$<TARGET_FILE:ndlink>"
  CHAT_SOURCE_DIR="${CMAKE_SOURCE_DIR}/tests/corpus/ndinsight"
  CHAT_INCLUDE_DIR="${CMAKE_SOURCE_DIR}/tests/corpus/include"
  CHAT_GOLDEN_DIR="${CMAKE_SOURCE_DIR}/tests/ndlink/chat"
  CHAT_REAL_OBJECT_DIR="${CMAKE_SOURCE_DIR}/tests/bytes/golden"
  CHAT_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/chat")
add_test(NAME ndlink_chat COMMAND ndlink_chat)
set_tests_properties(ndlink_chat PROPERTIES SKIP_RETURN_CODE 77)

# The real ND Linker B01 (under nd500x) links the NRF module that `ndlink --emit-nrf` writes
# from OUR object, for every probe of tests/ndlink/REALNRF, and the domain it makes is
# compared byte for byte with the real one (tests/ndlink/whole). Needs bash, python3, nd500-as
# and nd500x with the vendor SYSTEM folder (ND500X, VENDOR_ROOT); without them it prints NOT
# RUN and exits 77, which ctest shows as "Skipped" - not as passed.
find_program(NDLINK_BASH bash)
# On Windows, System32\bash.exe is the WSL launcher: it runs the script inside WSL, where a
# Windows path such as E:/... names nothing ("No such file or directory"). Only a bash that
# runs on Windows itself (Git Bash, MSYS2) can run these scripts.
if(WIN32 AND NDLINK_BASH MATCHES "[Ss]ystem32")
  message(STATUS "bash is the WSL launcher (${NDLINK_BASH}): realnrf_nd500 and emitnrf_bytes_nd500 are NOT RUN")
  unset(NDLINK_BASH CACHE)
  set(NDLINK_BASH "")
endif()
if(NDLINK_BASH)
  add_test(NAME realnrf_nd500
    COMMAND ${NDLINK_BASH} ${CMAKE_SOURCE_DIR}/tools/oracle/realnrf-check.sh
            $<TARGET_FILE:planc_driver> $<TARGET_FILE:ndlink>)
  set_tests_properties(realnrf_nd500 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 3600)
  # Our NRF is the real compiler's NRF, byte for byte (tests/bytes/golden/NAME.NRF); needs
  # only nd500-as, no emulator.
  add_test(NAME emitnrf_bytes_nd500
    COMMAND ${NDLINK_BASH} ${CMAKE_SOURCE_DIR}/tools/oracle/emitnrf-bytes-check.sh
            $<TARGET_FILE:planc_driver> $<TARGET_FILE:ndlink>)
  set_tests_properties(emitnrf_bytes_nd500 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 600)
endif()

# The ND-100 :PROG linker (prog.h). Part 1 needs nothing outside this repository: hand-made
# BRF units, one loading rule each. Part 2 links the tutorial programs' real objects
# (tests/nd100-golden/NAME.BRF) with the real PLANC-1BANK-F00 library and compares the
# result with the :PROG the real BRF-LINKER wrote (tests/nd100-golden/NAME.PROG). Set
# NDLINK_PLANC1BANK_LIB to the path of PLANC-1BANK-F00:BRF; without it the program prints
# NOT RUN and exits with 77, which ctest shows as "Skipped".
add_executable(ndlink_prog_tests tests/test_prog.c)
target_link_libraries(ndlink_prog_tests PRIVATE ndlinklib)
target_compile_definitions(ndlink_prog_tests PRIVATE
  PROG_GOLDEN_DIR="${CMAKE_SOURCE_DIR}/tests/nd100-golden")
add_test(NAME ndlink_prog_unit COMMAND ndlink_prog_tests)
add_test(NAME ndlink_prog_tutorial COMMAND ndlink_prog_tests --real)
set_tests_properties(ndlink_prog_tutorial PROPERTIES SKIP_RETURN_CODE 77)
