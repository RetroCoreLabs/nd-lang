# ndlibxmsg: XMSG for native PLANC programs - the message system of one host (a kernel
# model and a server process), the connection a program makes to it, and the XMP routines
# of the COSMOS programmers library for PLANC on top. Plain C99 and sockets.
#
# libndlibxmsg.a   what a chat program links, after its own C file and before libplanc
# ndxmsgd          the message system process: start it once (START-XMSG)
add_library(ndlibxmsg STATIC
  xmsg_kernel.c
  xmsg_net.c
  xmsg_server.c
  xmsg_client.c
  xmp_planc.c
)
target_include_directories(ndlibxmsg PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/src/planc/runtime)
if(WIN32)
  target_link_libraries(ndlibxmsg PUBLIC ws2_32)
endif()

add_executable(ndxmsgd xmsgd.c)
target_link_libraries(ndxmsgd PRIVATE ndlibxmsg)
