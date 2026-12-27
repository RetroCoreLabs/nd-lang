# Build of the new PLANC compiler. Plain C99, no dependencies.
#
#   cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
#
cmake_minimum_required(VERSION 3.16)
project(nd_lang C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# The test programs share one runcmd.h (run a program with no shell).
include_directories(${CMAKE_SOURCE_DIR}/tests/common)
# The user file every SINTRAN root a test makes gets (tests/common/tmproot.h tmproot_users).
add_compile_definitions(SINTRAN_USERS_JSON="${CMAKE_SOURCE_DIR}/tools/sintran-users.json")
# The logical-device start values (DEVICES.JSON) of the same roots (tests/common/tmproot.h tmproot_devices).
add_compile_definitions(SINTRAN_DEVICES_JSON="${CMAKE_SOURCE_DIR}/tools/sintran-devices.json")

# One set of warning flags, for GCC and Clang. On Windows the tool chain of this project
# family is MinGW GCC (w64devkit) with CMake and Ninja, as in the sibling repository
# nd500x; no other Windows compiler is supported.
add_compile_options(-Wall -Wextra -Wpedantic -Werror)

# The front end: one library for the compiler driver, the linter and the language server.
add_library(plancfe STATIC
  src/planc/fe/lexer.c
  src/planc/fe/parse.c
  src/planc/fe/lower.c
  src/planc/fe/support.c
  src/planc/fe/symkey.c
  src/planc/fe/grammar.c
  src/planc/fe/messages.c
  src/planc/fe/order.c
  src/planc/fe/stmt.c
  src/planc/fe/realnum.c
  src/planc/fe/realnum100.c
)
target_include_directories(plancfe PUBLIC src/planc/fe)

# The ND-500 back end: intermediate form to assembly text for nd500-as.
add_library(plancbe500 STATIC
  src/planc/be-nd500/emit.c
  src/planc/be-nd500/jumps.c
)
target_include_directories(plancbe500 PUBLIC src/planc/be-nd500 src/planc/ir)

# Unit tests. One program, run by ctest.
enable_testing()
add_executable(planc_unit_tests
  tests/unit/test_main.c
  tests/unit/test_lexer.c
  tests/unit/test_lexer_oracle.c
  tests/unit/test_corpus.c
  tests/unit/test_corpus_compile.c
  tests/unit/test_parser_oracle.c
  tests/unit/test_files.c
  tests/unit/test_diag_text.c
  tests/unit/test_layout.c
  tests/unit/test_be_nd500.c
  tests/unit/test_be_nd100.c
  tests/unit/test_jumps_nd500.c
  tests/unit/test_macros.c
  tests/unit/test_using.c
  tests/unit/test_types.c
  tests/unit/test_symbols.c
  tests/unit/test_order.c
  tests/unit/test_stmt.c
  tests/unit/test_realnum.c
  tests/unit/test_realnum100.c
  tests/unit/test_be_c.c
  tests/unit/test_tree.c
)
target_link_libraries(planc_unit_tests PRIVATE plancfe plancbe500 plancbe100)
# Where the checked-in test programs are. Passed in by the build so that no path is
# written into a source file.
target_compile_definitions(planc_unit_tests PRIVATE
  PLANC_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests"
  PLANC_TEST_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME unit COMMAND planc_unit_tests)
# The one PLANC program: planc compiles, planc --lsp is the editor mode (the language
# server, src/planc/lsp), planc --lint the linter (src/planc/lint). The target is planc_driver
# because "planc" is the target of the runtime library (src/planc/runtime/, libplanc); the file
# is planc.
add_executable(planc_driver src/planc/driver/planc.c)
set_target_properties(planc_driver PROPERTIES OUTPUT_NAME planc)
target_link_libraries(planc_driver PRIVATE plancfe plancbe500 planclsp)

# The PLANC colouring grammar (vscode/syntaxes/planc.tmLanguage.json) must call a word what
# the compiler calls a word: its word rules are generated from `planc --grammar`
# (docs/plan-npl-mac-editor.md, D6; vscode/scripts/gen-grammar.js). This test fails when
# the file is not what the compiler says. It needs node; without node it is not run, and
# says so.
find_program(NODE_EXECUTABLE node)
if(NODE_EXECUTABLE)
    add_test(NAME planc_grammar
             COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/vscode/scripts/gen-grammar.js
                     --planc $<TARGET_FILE:planc_driver> --check)
else()
    message(STATUS "node not found: the test planc_grammar is NOT RUN")
endif()
add_subdirectory(src/ndtools/nrf)
add_subdirectory(src/ndtools/ndlink)
add_subdirectory(src/planc/lint)
add_subdirectory(src/planc/lsp)
add_subdirectory(src/npl/lsp)
add_subdirectory(src/planc/be-c)
add_subdirectory(src/planc/runtime)
add_subdirectory(tests/host)
add_subdirectory(tests/moncall)
add_subdirectory(src/planc/run)
add_subdirectory(src/ndtools/brf)
add_subdirectory(tests/bytes)
add_subdirectory(src/planc/be-nd100)
# The shell lane of the ND-100 oracle (tools/oracle/shell100.py): when a run falls back to SINTRAN,
# the line of shell-fallback.tsv, and how the console text is cut. Needs python3 only; without it
# the test is not made, and says so.
find_program(ORACLE_PYTHON3 python3)
if(ORACLE_PYTHON3)
  add_test(NAME oracle_shell100_unit
           COMMAND ${ORACLE_PYTHON3} ${CMAKE_CURRENT_SOURCE_DIR}/tools/oracle/test_shell100.py)
  # tools/npl/kernel-match.py: which kernel routines are proved to come from NPL source lines.
  add_test(NAME npl_kernel_match_unit
           COMMAND ${ORACLE_PYTHON3} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/npl/test_kernel_match.py)
  # tools/npl/test_build_macros.py: the rebuilt L07 build-file macros through our mac, against the L07 words.
  add_test(NAME npl_build_macros_unit
           COMMAND ${ORACLE_PYTHON3} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/npl/test_build_macros.py $<TARGET_FILE:mac>)
  # tools/npl/unit-map.py: where each NPL unit sits in the carved SINTRAN images.
  add_test(NAME npl_unit_map_unit
           COMMAND ${ORACLE_PYTHON3} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/npl/test_unit_map.py)
  # tools/npl/disk-reverse.py: NPL from the words of a carved routine; the decoder over all 65536 words with our mac;
  # declare_walk_data compiles with our npl.
  add_test(NAME npl_disk_reverse_unit
           COMMAND ${ORACLE_PYTHON3} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/npl/test_disk_reverse.py
                   $<TARGET_FILE:mac> ${CMAKE_CURRENT_BINARY_DIR}/npl_disk_reverse_unit $<TARGET_FILE:npl>)
  # tools/npl/segment-walk.py: our control-flow walk of a carved segment (calls, frame returns, pointer cells).
  add_test(NAME npl_segment_walk_unit
           COMMAND ${ORACLE_PYTHON3} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/npl/test_segment_walk.py $<TARGET_FILE:mac>)
  # tools/npl/decompile-corpus.py: the words-to-NPL table mined from the SINTRAN units.
  add_test(NAME npl_decompile_corpus_unit
           COMMAND ${ORACLE_PYTHON3} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/npl/test_decompile_corpus.py)
  # tools/npl/npl-wash.py: ND's NPL source washed, and a decompiled text compared with it routine by routine.
  add_test(NAME npl_wash_unit
           COMMAND ${ORACLE_PYTHON3} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/npl/test_npl_wash.py)
  # tools/npl/segment-symbols.py: one segment's symbol list from a version's symbol folder (K05 has no
  # per-segment lists in the carve).
  add_test(NAME npl_segment_symbols_unit
           COMMAND ${ORACLE_PYTHON3} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/npl/test_segment_symbols.py)
else()
  message(STATUS "python3 not found: the test oracle_shell100_unit is NOT RUN")
endif()
# The tutorial programs run on the real PLANC-100 F (tests/tutorial/ND100), built by our tool
# chain and run under SINTRAN on nd100x; output against the real .out (tests/tutorial/nd100-gate.sh).
# Programs that do not pass yet: tests/tutorial/ND100-OPEN, each with its BUGS.md entry. Needs what
# e2e_nd100 needs (ND100X, ND100_IMAGE, nd100-as, ndtool); without them NOT RUN (exit 77, "Skipped").
# On Windows, the bash.exe in System32 is the WSL launcher: it runs the script inside WSL, where a
# Windows path such as E:/... names nothing ("No such file or directory"). Only a bash that runs
# on Windows itself (Git Bash, MSYS2, as in the CI) can run the gate; the same rule as
# src/ndtools/ndlink/CMakeLists.txt (NDLINK_BASH).
find_program(TUTORIAL_BASH bash)
if(WIN32 AND TUTORIAL_BASH MATCHES "[Ss]ystem32")
  message(STATUS "bash is the WSL launcher (${TUTORIAL_BASH}): tutorial_nd100 is NOT RUN")
  unset(TUTORIAL_BASH CACHE)
  set(TUTORIAL_BASH "")
endif()
if(TUTORIAL_BASH)
  add_test(NAME tutorial_nd100
           COMMAND ${TUTORIAL_BASH} ${CMAKE_CURRENT_SOURCE_DIR}/tests/tutorial/nd100-gate.sh
                   $<TARGET_FILE:planc_driver> $<TARGET_FILE:aout2brf>
                   ${CMAKE_CURRENT_BINARY_DIR}/tutorial_nd100)
  set_tests_properties(tutorial_nd100 PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800
                       RESOURCE_LOCK nd100_emulator)  # one nd100x user at a time: src/planc/run/CMakeLists.txt
  # The tutorial programs as .snx modules (docs/snx-format.md), with the ND-500's REAL so the
  # output can be compared with the real compiler's: PLANC -> C -> wasm32 with wasi-sdk, run under the stand-in host tools/snx/run-snx.cjs (tests/snx/gate.sh). Needs
  # WASI_SDK set to the wasi-sdk folder and node; without them NOT RUN (exit 77, "Skipped").
  add_test(NAME snx_tutorial
           COMMAND ${TUTORIAL_BASH} ${CMAKE_CURRENT_SOURCE_DIR}/tests/snx/gate.sh
                   $<TARGET_FILE:planc_driver> ${CMAKE_CURRENT_BINARY_DIR}/snx_tutorial nd)
  set_tests_properties(snx_tutorial PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)
  # The same with REAL as the PC's IEEE arithmetic, the default of a .snx program; the REAL
  # programs that print other digits by design are in tests/snx/SNX-OPEN-IEEE (BUGS.md W3).
  add_test(NAME snx_tutorial_ieee
           COMMAND ${TUTORIAL_BASH} ${CMAKE_CURRENT_SOURCE_DIR}/tests/snx/gate.sh
                   $<TARGET_FILE:planc_driver> ${CMAKE_CURRENT_BINARY_DIR}/snx_tutorial_ieee ieee)
  set_tests_properties(snx_tutorial_ieee PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)
  # planc --counts and the rule tools/snx/build-snx.sh keeps on the counts (tests/snx/counts-test.sh;
  # docs/how-it-builds.md, "Error and warning counts"). driver_counts needs nothing outside the
  # repository; snx_counts needs WASI_SDK, without it NOT RUN (exit 77, "Skipped").
  add_test(NAME driver_counts
           COMMAND ${TUTORIAL_BASH} ${CMAKE_CURRENT_SOURCE_DIR}/tests/snx/counts-test.sh driver
                   $<TARGET_FILE:planc_driver> ${CMAKE_CURRENT_BINARY_DIR}/driver_counts)
  add_test(NAME snx_counts
           COMMAND ${TUTORIAL_BASH} ${CMAKE_CURRENT_SOURCE_DIR}/tests/snx/counts-test.sh snx
                   $<TARGET_FILE:planc_driver> ${CMAKE_CURRENT_BINARY_DIR}/snx_counts)
  set_tests_properties(snx_counts PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 600)
  # The screen library in PLANC (src/planc/runtime/screen-planc/VTLIB.PLNC), built for the PC, against the
  # bytes the REAL VTM sent on the ND-500 for the same probes (tests/screen/gate.sh, golden/).
  # Needs VTM_TABLE naming the Norsk Data file DDBTABLES-E:VTM; without it NOT RUN (exit 77).
  add_test(NAME screen_gate
           COMMAND ${TUTORIAL_BASH} ${CMAKE_CURRENT_SOURCE_DIR}/tests/screen/gate.sh
                   $<TARGET_FILE:planc_driver> ${CMAKE_C_COMPILER} ${CMAKE_CURRENT_SOURCE_DIR}/src/planc/runtime
                   $<TARGET_FILE:planc> ${CMAKE_CURRENT_SOURCE_DIR}/tests/oracle/be
                   ${CMAKE_CURRENT_BINARY_DIR}/screen_gate)
  set_tests_properties(screen_gate PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 600)
  # No line of the screen library may be one the real PLANC-100 F refuses (LINE IS TOO LONG at
  # 150 characters; tests/screen/line-length.sh). Needs nothing outside the repository.
  add_test(NAME screen_line_length
           COMMAND ${TUTORIAL_BASH} ${CMAKE_CURRENT_SOURCE_DIR}/tests/screen/line-length.sh
                   ${CMAKE_CURRENT_SOURCE_DIR}/src/planc/runtime)
  # The XMSG measuring peer (tools/xmsg-peer): two copies on one TCP line, ACKs held back and then
  # given (tools/xmsg-peer/test.sh). Builds it with gcc from external/ndmonlib's libxmsg; POSIX only.
  if(NOT WIN32)
    add_test(NAME xmsg_peer
             COMMAND ${TUTORIAL_BASH} ${CMAKE_CURRENT_SOURCE_DIR}/tools/xmsg-peer/test.sh
                     ${CMAKE_CURRENT_BINARY_DIR}/xmsg_peer_test)
    set_tests_properties(xmsg_peer PROPERTIES TIMEOUT 120)
    # tools/image/lane2-nd100.sh keeps all a program printed in run.txt, also when keys were typed
    # while it ran; the machine is a fixed console dialogue (tools/image/test/fake-sintran.sh).
    add_test(NAME lane2_nd100_capture
             COMMAND ${TUTORIAL_BASH} ${CMAKE_CURRENT_SOURCE_DIR}/tools/image/test/test-lane2-nd100.sh
                     ${CMAKE_CURRENT_BINARY_DIR}/lane2_nd100_test)
    set_tests_properties(lane2_nd100_capture PROPERTIES TIMEOUT 120)
    # tools/image/lane2-lib.sh: text printed after a look and before the next typing reaches the
    # transcript (lane2-commands.sh and every script that sources lane2-lib.sh).
    add_test(NAME lane2_lib_capture
             COMMAND ${TUTORIAL_BASH} ${CMAKE_CURRENT_SOURCE_DIR}/tools/image/test/test-lane2-lib.sh
                     ${CMAKE_CURRENT_BINARY_DIR}/lane2_lib_test)
    set_tests_properties(lane2_lib_capture PROPERTIES TIMEOUT 120)
  endif()
endif()
# The MAC assembler (source from the TSS repository, docs/plan-npl-mac-editor.md phases 5 and 6): targets mac, mac_unit_tests, test mac_unit.
add_subdirectory(src/mac)

# toolchain/: the ND-100 and ND-500 host tools (nd100-as, nd100-ld, nd100-dis, nd100-pcc, nd500-as,
# nd500-ld, nd500-cc, ...), each built with its own Makefile. See toolchain/README.md.
# Their Makefiles and configure need a Unix shell and make: on by default on Linux and macOS,
# off on Windows (the MinGW build has no make on its path, and the tools use fork and wait).
if(WIN32)
  set(NDLANG_TOOLCHAIN_DEFAULT OFF)
else()
  set(NDLANG_TOOLCHAIN_DEFAULT ON)
endif()
option(NDLANG_TOOLCHAIN "Build the ND-100 and ND-500 host tools in toolchain/" ${NDLANG_TOOLCHAIN_DEFAULT})
if(NDLANG_TOOLCHAIN)
  add_subdirectory(toolchain)
else()
  # Said by name, so a build without them is never taken for a full one.
  set(_tc_why "NDLANG_TOOLCHAIN is OFF")
  if(WIN32)
    set(_tc_why "not on Windows: the Makefiles and configure need a Unix shell and make, and the tools use fork and wait")
  endif()
  # The programs a Linux build installs from toolchain/ (bin/ and libexec/ of its prefix).
  foreach(_tc nd100-as nd100-nd-bsd-pcc nd100-nd-bsd-p++ nd100-nd-bsd-pcpp nd100-nd-bsd-cpp
              nd100-nd-bsd-ccom nd100-nd-bsd-cc2 nd100-ld nd100-dump nd100-dis nd100-libc
              nd500-as nd500-ld nd500-cc nd500-cc1 nd500-cc2 nd500-cpp nd500-dis nd500-dump
              nd500-mkfs nd500-mkproto nd500-opcodes nd500-splitseg nd500-symorder)
    message(STATUS "toolchain: ${_tc} NOT BUILT (${_tc_why})")
  endforeach()
endif()
# sintran-browser: the data of the SINTRAN kernel browser page (docs/guide/tool-sintran-browser.md).
add_subdirectory(src/sintran-browser)

# The NPL (NORD PL) compiler: MAC text out, compared byte for byte with the real compiler's
# output (tests/npl/probes, golden files from tools/oracle/run-probes-npl.sh). Shares no code
# with the PLANC front end. See docs/npl/plan.md.
add_library(nplcore STATIC src/npl/compiler/npl.c)
target_include_directories(nplcore PUBLIC src/npl/compiler)
# The one NPL program: compiler on the command line, and with --lsp the language server (npllsp, src/npl/lsp).
add_executable(npl src/npl/compiler/main.c)
target_link_libraries(npl PRIVATE nplcore npllsp)
add_executable(npl_unit_tests tests/npl/test_npl.c)
target_link_libraries(npl_unit_tests PRIVATE nplcore)
target_compile_definitions(npl_unit_tests PRIVATE NPL_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests")
add_test(NAME npl_unit COMMAND npl_unit_tests)
# Reverse NPL (docs/npl/reverse-npl.md): MAC text back to NPL source, reading the compiler's own tables backwards.
# Every result is proved by a round trip through the compiler; the test does it over the probes.
add_library(nplrev STATIC src/npl/reverse/nplrev.c)
target_include_directories(nplrev PUBLIC src/npl/reverse)
target_link_libraries(nplrev PUBLIC nplcore)
add_executable(npl-rev src/npl/reverse/main.c)
target_link_libraries(npl-rev PRIVATE nplrev)
add_executable(npl_rev_unit_tests tests/npl/test_nplrev.c)
target_link_libraries(npl_rev_unit_tests PRIVATE nplrev)
target_compile_definitions(npl_rev_unit_tests PRIVATE NPL_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests")
add_test(NAME npl_rev_unit COMMAND npl_rev_unit_tests)
# The surviving SINTRAN units as reverse round trips, per routine (plan-npl-mac-editor.md, Reverse NPL step 2). The units
# are outside the repository (NPL_UNITS_DIR, default $HOME/npl-work): without them NOT RUN (exit 77, "Skipped").
add_executable(npl_rev_units_tests tests/npl/test_nplrev_units.c)
target_link_libraries(npl_rev_units_tests PRIVATE nplrev)
target_compile_definitions(npl_rev_units_tests PRIVATE
  NPL_PRELUDE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/docs/measurements/npl-kernel-match-2026-12-19")
add_test(NAME npl_rev_units COMMAND npl_rev_units_tests)
set_tests_properties(npl_rev_units PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)

# The NPL colouring grammar (vscode-npl/syntaxes/npl.tmLanguage.json) must call a word what the compiler calls a word:
# its word rules are generated from `npl --grammar` (docs/plan-npl-mac-editor.md, D6). This test fails
# when the file is not what the compiler says. It needs node; without node it is not run, and says so.
find_program(NODE_EXECUTABLE node)
if(NODE_EXECUTABLE)
    add_test(NAME npl_grammar
             COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/vscode-npl/scripts/gen-grammar.js --npl $<TARGET_FILE:npl> --check)
    add_test(NAME mac_grammar
             COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/vscode-npl/scripts/gen-mac-grammar.js --mac $<TARGET_FILE:mac> --check)
    # The NPL tutorial (docs/tutorial-npl): every block equals the file it names, and our compiler writes the same MAC text,
    # messages and listing as the real compiler for every example (tests/npl/tutorial/check.js).
    add_test(NAME npl_tutorial
             COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/npl/tutorial/check.js --npl $<TARGET_FILE:npl>)
else()
    message(STATUS "node not found: the tests npl_grammar and npl_tutorial are NOT RUN")
endif()

# `cmake --install <build> --prefix <folder>` (and `make install PREFIX=<folder>`): the same
# programs and runtime files a release archive holds (.github/workflows/build.yml, Stage).
# planc-run has the folders of the machine that built it as its defaults (src/planc/run/CMakeLists.txt);
# an installed copy is run with --planc, --runtime, --lib and --cc given.
install(TARGETS planc_driver npl mac ndlink planc_run aout2brf brfdump sintran-browser
        RUNTIME DESTINATION bin)
install(TARGETS planc ARCHIVE DESTINATION lib)
install(FILES src/planc/runtime/planc_rt.h DESTINATION include)
