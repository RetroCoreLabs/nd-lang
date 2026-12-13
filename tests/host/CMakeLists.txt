# Tests of the host path: unit tests of the runtime library, and the gate - every probe
# compiled to C, built with the C compiler CMake found, run, and compared with what the
# real PLANC-500 program printed.
add_executable(host_unit_tests test_runtime.c)
target_link_libraries(host_unit_tests PRIVATE planc)
add_test(NAME host_unit COMMAND host_unit_tests)

# Unit tests of the monitor call binding (src/planc/runtime/planc_mon_ndmon.c). A program of its
# own, because it starts and stops the monitor library and leaves stopped calls with
# longjmp; its ctest name starts with host_unit so that "-R host_unit" runs both. It
# reads two headers of ndmonlib to count the handlers and to point the SINTRAN root at
# a directory of the build tree.
add_executable(host_real_tests test_real.c)
target_link_libraries(host_real_tests PRIVATE planc)
add_test(NAME host_unit_real COMMAND host_real_tests)

# REAL as IEEE (src/planc/runtime/planc_real_ieee.inc): the runtime's REAL file built with the switch
# -DPLANC_REAL_IEEE, with the formatter it needs; the test has its own planc_stop.
add_executable(host_real_ieee_tests test_real_ieee.c
  ${CMAKE_SOURCE_DIR}/src/planc/runtime/planc_real.c ${CMAKE_SOURCE_DIR}/src/planc/runtime/planc_fmt.c)
target_include_directories(host_real_ieee_tests PRIVATE ${CMAKE_SOURCE_DIR}/src/planc/runtime)
target_compile_definitions(host_real_ieee_tests PRIVATE PLANC_REAL_IEEE=1)
add_test(NAME host_unit_real_ieee COMMAND host_real_ieee_tests)

add_executable(host_mon_tests test_mon_binding.c)
target_link_libraries(host_mon_tests PRIVATE planc)
target_include_directories(host_mon_tests PRIVATE ${CMAKE_SOURCE_DIR}/external/ndmonlib/include)
target_compile_definitions(host_mon_tests PRIVATE
  MON_TEST_ROOT="${CMAKE_CURRENT_BINARY_DIR}/mon_test_root")
# The test copies tools/sintran-users.json into this root as USERS.JSON before anything else creates it.
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/mon_test_root")
add_test(NAME host_unit_mon COMMAND host_mon_tests)

add_executable(e2e_host e2e_host.c)
add_dependencies(e2e_host planc_driver planc)
# Everything the test needs is passed in by the build: no environment variable, and no
# path written into a source file.
target_compile_definitions(e2e_host PRIVATE
  E2E_PLANCC="$<TARGET_FILE:planc_driver>"
  E2E_CC="${CMAKE_C_COMPILER}"
  E2E_CFLAGS="${CMAKE_C_FLAGS}"
  E2E_RUNTIME_INCLUDE="${CMAKE_SOURCE_DIR}/src/planc/runtime"
  E2E_RUNTIME_LIB="$<TARGET_FILE:planc>"
  E2E_PROBE_DIR="${CMAKE_SOURCE_DIR}/tests/oracle"
  E2E_HOST_PROBE_DIR="${CMAKE_SOURCE_DIR}/tests/host/probes"
  E2E_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME e2e_host COMMAND e2e_host)

# The same gate with planc -g: the C text with its #line lines (src/planc/be-c/emit_c.h) must
# build with the same warnings as errors and print the same bytes.
add_executable(e2e_host_g e2e_host.c)
add_dependencies(e2e_host_g planc_driver planc)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/with_g")
target_compile_definitions(e2e_host_g PRIVATE
  E2E_PLANC_G=1
  E2E_PLANCC="$<TARGET_FILE:planc_driver>"
  E2E_CC="${CMAKE_C_COMPILER}"
  E2E_CFLAGS="${CMAKE_C_FLAGS}"
  E2E_RUNTIME_INCLUDE="${CMAKE_SOURCE_DIR}/src/planc/runtime"
  E2E_RUNTIME_LIB="$<TARGET_FILE:planc>"
  E2E_PROBE_DIR="${CMAKE_SOURCE_DIR}/tests/oracle"
  E2E_HOST_PROBE_DIR="${CMAKE_SOURCE_DIR}/tests/host/probes"
  E2E_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/with_g")
add_test(NAME e2e_host_g COMMAND e2e_host_g)

# The same four steps for the programs of the tutorial (tests/tutorial/MANIFEST) that have
# a real output: the same source in its tutorial mode, with the programs that do not pass
# natively yet in tests/tutorial/HOST-OPEN, each with its BUGS.md entry (PLAN.md phase 8
# todo 1 (b)).
add_executable(tutorial_host e2e_host.c)
add_dependencies(tutorial_host planc_driver planc)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/tutorial")
target_compile_definitions(tutorial_host PRIVATE
  E2E_TUTORIAL=1
  E2E_PLANCC="$<TARGET_FILE:planc_driver>"
  E2E_CC="${CMAKE_C_COMPILER}"
  E2E_CFLAGS="${CMAKE_C_FLAGS}"
  E2E_RUNTIME_INCLUDE="${CMAKE_SOURCE_DIR}/src/planc/runtime"
  E2E_RUNTIME_LIB="$<TARGET_FILE:planc>"
  E2E_PROBE_DIR="${CMAKE_SOURCE_DIR}/tests/tutorial"
  E2E_NAMES_DIR="${CMAKE_SOURCE_DIR}/tests/oracle/be"
  E2E_HOST_PROBE_DIR="${CMAKE_SOURCE_DIR}/tests/host/probes"
  E2E_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/tutorial")
add_test(NAME tutorial_host COMMAND tutorial_host)
set_tests_properties(tutorial_host PROPERTIES TIMEOUT 1800)

# Unit tests of the monitor call routines MON1 ... MN120 (src/planc/runtime/planc_monlib.c). Its
# ctest name starts with host_unit so that "-R host_unit" runs it with the other two.
add_executable(host_monlib_tests test_monlib.c)
target_link_libraries(host_monlib_tests PRIVATE planc)
target_include_directories(host_monlib_tests PRIVATE ${CMAKE_SOURCE_DIR}/external/ndmonlib/include)
target_compile_definitions(host_monlib_tests PRIVATE
  MON_TEST_ROOT="${CMAKE_CURRENT_BINARY_DIR}/monlib_test_root")
add_test(NAME host_unit_monlib COMMAND host_monlib_tests)

# Unit tests of the host handlers 36B, 66B, 214B, 267B, 307B (src/planc/runtime/planc_monx.c): they
# link the object itself, as a chat program does.
add_executable(host_monx_tests test_monx.c $<TARGET_OBJECTS:planc_monx>)
target_link_libraries(host_monx_tests PRIVATE planc)
target_include_directories(host_monx_tests PRIVATE ${CMAKE_SOURCE_DIR}/external/ndmonlib/include)
add_test(NAME host_unit_monx COMMAND host_monx_tests)

# Unit tests of ndlibxmsg (src/planc/runtime/ndlibxmsg): the kernel, the server and client over a
# loopback socket (run in one process), and the XMP routines of the COSMOS library.
add_executable(host_xmsg_tests test_xmsg.c)
target_link_libraries(host_xmsg_tests PRIVATE ndlibxmsg planc)
add_test(NAME host_unit_xmsg COMMAND host_xmsg_tests)

# Unit tests of src/planc/runtime/xmp_snx.c, the XMP routines of a .snx program: built here with
# planc_mon_bind_call renamed to test_mon_call, which the test defines to record each
# monitor call and answer it from a script.
add_executable(host_xmp_snx_tests test_xmp_snx.c ${CMAKE_SOURCE_DIR}/src/planc/runtime/xmp_snx.c)
target_link_libraries(host_xmp_snx_tests PRIVATE planc)
target_compile_definitions(host_xmp_snx_tests PRIVATE planc_mon_bind_call=test_mon_call)
add_test(NAME host_unit_xmp_snx COMMAND host_xmp_snx_tests)

# Unit tests of ndlibscreen (src/planc/runtime/ndlibscreen): the byte strings are those the real
# VTM and PLANC-SCREEN-H sent to a VT100 on real SINTRAN.
add_executable(host_screen_tests test_screen.c)
target_link_libraries(host_screen_tests PRIVATE ndlibscreen planc)
target_include_directories(host_screen_tests PRIVATE ${CMAKE_SOURCE_DIR}/external/ndmonlib/include)
add_test(NAME host_unit_screen COMMAND host_screen_tests)

# ---- the chat on the host ---------------------------------------------------------------
# The chat server and client of the NDInsight repository (tests/corpus/ndinsight, the same
# bytes), compiled to C by planc and linked with libplanc, ndlibxmsg and, for the client,
# ndlibscreen. planc_monx (host handlers for five monitor calls ndmonlib has only a stub
# for) is linked as an object: owner question Q19, src/planc/runtime/planc_monx.c.
set(CHAT_SOURCES ${CMAKE_SOURCE_DIR}/tests/corpus/ndinsight)
set(CHAT_INCLUDES ${CMAKE_SOURCE_DIR}/tests/corpus/include)

# One generated C file for one source of one program: CHATLIB is in both programs and gets
# a file of its own in each (two targets may not share the output of one command).
function(chat_c program source out_var)
  set(out ${CMAKE_CURRENT_BINARY_DIR}/${program}_${source}.c)
  add_custom_command(OUTPUT ${out}
    COMMAND planc_driver --emit c -I ${CHAT_INCLUDES} ${CHAT_SOURCES}/${source}.PLNC -o ${out}
    DEPENDS planc_driver ${CHAT_SOURCES}/${source}.PLNC
    COMMENT "planc --emit c ${source} (${program})")
  set(${out_var} ${out} PARENT_SCOPE)
endfunction()

chat_c(chat_host_server CHATSV sv_main)
chat_c(chat_host_server CHATLIB sv_lib)
add_executable(chat_host_server ${sv_main} ${sv_lib} $<TARGET_OBJECTS:planc_monx>)
target_link_libraries(chat_host_server PRIVATE ndlibxmsg planc)

chat_c(chat_host_client CHAT cl_main)
chat_c(chat_host_client CHATARR cl_arr)
chat_c(chat_host_client CHATLIB cl_lib)
add_executable(chat_host_client ${cl_main} ${cl_arr} ${cl_lib} $<TARGET_OBJECTS:planc_monx>)
target_link_libraries(chat_host_client PRIVATE ndlibscreen ndlibxmsg planc)

# The pair, run: ndxmsgd, the server, the client with the script of the real runs, and the
# client's screen stream against the real one. POSIX only.
add_executable(e2e_chat_host e2e_chat_host.c)
add_dependencies(e2e_chat_host ndxmsgd chat_host_server chat_host_client)
target_compile_definitions(e2e_chat_host PRIVATE
  E2E_NDXMSGD="$<TARGET_FILE:ndxmsgd>"
  E2E_CHAT_SERVER="$<TARGET_FILE:chat_host_server>"
  E2E_CHAT_CLIENT="$<TARGET_FILE:chat_host_client>"
  E2E_REAL_STREAM="${CMAKE_SOURCE_DIR}/tests/host/chat/real-client-console.bin"
  E2E_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME e2e_chat_host COMMAND e2e_chat_host)
set_tests_properties(e2e_chat_host PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

# Unit tests of the terminal module (src/planc/runtime/planc_term.c) with a real pipe as standard
# input. POSIX only; on Windows it says NOT RUN (77).
add_executable(host_term_tests test_term.c)
target_link_libraries(host_term_tests PRIVATE planc)
add_test(NAME host_unit_term COMMAND host_term_tests)
set_tests_properties(host_unit_term PROPERTIES SKIP_RETURN_CODE 77)

# A PLANC program debugged on the PC with gdb (tests/host/gdb_host.sh): planc-run --on host
# --debug PORT runs it under gdbserver; gdb in batch mode stops on a PLANC line and checks
# the call chain and two values. Only where gdb, gdbserver and a POSIX shell are found.
if(NOT WIN32)
  find_program(PLANC_GDB gdb)
  find_program(PLANC_GDBSERVER gdbserver)
  if(PLANC_GDB AND PLANC_GDBSERVER)
    add_test(NAME gdb_host
             COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/gdb_host.sh $<TARGET_FILE:planc_run>
                     ${PLANC_GDB} ${CMAKE_CURRENT_BINARY_DIR}/gdb_host 4631)
    set_tests_properties(gdb_host PROPERTIES ENVIRONMENT "GDBSERVER=${PLANC_GDBSERVER}" TIMEOUT 120)
  endif()
endif()
