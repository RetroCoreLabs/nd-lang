# ndlibscreen: the screen routines of the chat client for native PLANC programs - the
# VTM routines it calls (VTPCUR, VTDSCR, VTCREC, VTWBUF, VTINBT) and the PLANC-SCREEN-H
# routines (BYTDIS, INTDIS, FRAME, FULLBAR, BLANKSCREEN, RESETSCREEN), written for a VT100
# terminal (terminal type 6). Plain C99.
add_library(ndlibscreen STATIC
  vt100.c
  vtm_planc.c
  screen_planc.c
)
target_include_directories(ndlibscreen PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/src/planc/runtime)
target_include_directories(ndlibscreen PRIVATE ${CMAKE_SOURCE_DIR}/external/ndmonlib/include)
