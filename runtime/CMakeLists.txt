# libplanc: what a PLANC program compiled to C needs at run time - the storage of the
# program, the ND-500's integer arithmetic, and the routines of the ND runtime library
# and of the SINTRAN monitor that the compiler calls. Plain C99, no dependencies.
add_library(planc STATIC
  planc_core.c
  planc_arith.c
  planc_io.c
  planc_lib.c
)
target_include_directories(planc PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
