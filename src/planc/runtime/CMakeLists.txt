# libplanc: what a PLANC program compiled to C needs at run time - the storage of the
# program, the ND-500's integer arithmetic, the routines of the ND runtime library the
# compiler calls, and the SINTRAN monitor calls. Plain C99. One dependency: ndmonlib,
# the library that carries out monitor calls (the submodule external/ndmonlib).

# ndmonlib is built by its own CMakeLists.txt: the target is the static library `mon`.
# Added as a subdirectory it leaves its tests out by itself (they are only built when it
# is the top project) and it has no tools to build.
#
# It is built with ITS OWN flags, not ours. It asks for C11 and for -Wall -Wextra
# -Wno-unused-parameter; our -Wpedantic -Werror would stop on warnings in sources that
# are not ours to change (they are listed in docs/host/ndmonlib-review.md). A
# subdirectory takes over the compile options of the directory that adds it, so they are
# taken away for the moment it is added and put back for libplanc itself.
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/external/ndmonlib/CMakeLists.txt")
  message(FATAL_ERROR
    "The submodule external/ndmonlib is not there.\n"
    "  Fix: git submodule update --init --recursive external/ndmonlib")
endif()
#
# It also needs the compiler's extensions switched on (-std=gnu11, not -std=c11): its
# sources use POSIX names (strcasecmp, fileno, ftruncate, off_t, clock_gettime, ...)
# without asking the C library for them, and with strict C the headers do not declare
# them. The root CMakeLists.txt switches extensions off for our own code; they are on
# for the moment ndmonlib is added.
get_directory_property(planc_own_options COMPILE_OPTIONS)
set_directory_properties(PROPERTIES COMPILE_OPTIONS "")
set(planc_own_extensions ${CMAKE_C_EXTENSIONS})
set(CMAKE_C_EXTENSIONS ON)
add_subdirectory(${CMAKE_SOURCE_DIR}/external/ndmonlib ${CMAKE_BINARY_DIR}/ndmonlib)
set(CMAKE_C_EXTENSIONS ${planc_own_extensions})
set_directory_properties(PROPERTIES COMPILE_OPTIONS "${planc_own_options}")

# The objects of ndmonlib go INTO libplanc, so that a compiled PLANC program is linked
# with one library (the host gate, tests/host/e2e_host.c, hands the C compiler exactly
# that one file).
add_library(planc STATIC
  planc_core.c
  planc_arith.c
  planc_real.c
  planc_real_out.c
  planc_real_in.c
  planc_io.c
  planc_lib.c
  planc_monlib.c
  planc_filelib.c
  planc_term.c
  planc_mon_ndmon.c
  planc_monp.c
  planc_fmt.c
  $<TARGET_OBJECTS:mon>
  # cJSON, which ndmonlib reads the user file USERS.JSON with: its submodule
  # external/ndmonlib/external/cJSON, built by ndmonlib as the target cjson_objects.
  $<TARGET_OBJECTS:cjson_objects>
)
add_dependencies(planc mon)
target_include_directories(planc PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# Only planc_mon_ndmon.c reads ndmonlib's headers (<ndmon/mon.h>).
target_include_directories(planc PRIVATE ${CMAKE_SOURCE_DIR}/external/ndmonlib/include)
# planc_term.c asks a socket with select(); on Windows that is Winsock.
if(WIN32)
  target_link_libraries(planc PUBLIC ws2_32)
  # libplanc carries ndmonlib's objects; mon_password.c calls BCryptGenRandom.
  target_link_libraries(planc PUBLIC bcrypt)
endif()

# The host handlers for monitor calls ndmonlib has only a stub for (src/planc/runtime/planc_monx.c).
# An OBJECT library, not part of libplanc: a program has them only when this object is on
# its link line (the chat programs and the unit test). Owner question Q19, PLAN.md.
add_library(planc_monx OBJECT planc_monx.c)
target_include_directories(planc_monx PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/external/ndmonlib/include)

add_subdirectory(ndlibxmsg)

add_subdirectory(ndlibscreen)
