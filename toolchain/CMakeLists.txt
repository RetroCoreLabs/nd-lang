# toolchain/CMakeLists.txt - builds the ND-100 and ND-500 host tools that live in this folder.
#
# Each tool keeps its own Makefile (and nd100-pcc its autoconf configure). The source folder is
# copied into the build folder and built there, so the checkout stays free of build output.
# Everything is installed into <build>/toolchain/prefix first; `cmake --install` then puts it
# under CMAKE_INSTALL_PREFIX with the usual names (nd100-as, nd100-ld, nd100-dump, nd100-dis,
# nd100-nd-bsd-pcc, nd500-as, nd500-ld, nd500-cc, ...).
# Needs: make, a C compiler, awk, flex, bison/yacc (the same as the tools need on their own).
include(ExternalProject)
include(ProcessorCount)
ProcessorCount(TC_JOBS)
if(TC_JOBS EQUAL 0)
  set(TC_JOBS 1)
endif()

set(TC_PREFIX ${CMAKE_BINARY_DIR}/toolchain/prefix)
set(TC_WORK ${CMAKE_BINARY_DIR}/toolchain/work)
set(TC_SRC ${CMAKE_CURRENT_SOURCE_DIR})

# ND-100 assembler. Its Makefile builds in one step and installs into PREFIX/bin.
ExternalProject_Add(tc_nd100_as
  DOWNLOAD_COMMAND ${CMAKE_COMMAND} -E copy_directory ${TC_SRC}/nd100-as <SOURCE_DIR>
  SOURCE_DIR ${TC_WORK}/nd100-as
  BUILD_IN_SOURCE 1
  CONFIGURE_COMMAND ""
  BUILD_COMMAND make -j${TC_JOBS}
  INSTALL_COMMAND make install PREFIX=${TC_PREFIX}
  TEST_COMMAND "")

# ND-100 C compiler (PCC). configure for the ND-100 target, installed into the prefix.
ExternalProject_Add(tc_nd100_pcc
  DOWNLOAD_COMMAND ${CMAKE_COMMAND} -E copy_directory ${TC_SRC}/nd100-pcc <SOURCE_DIR>
  SOURCE_DIR ${TC_WORK}/nd100-pcc
  BUILD_IN_SOURCE 1
  CONFIGURE_COMMAND ./configure --target=nd100-nd-bsd --prefix=${TC_PREFIX}
  BUILD_COMMAND make -j${TC_JOBS}
  INSTALL_COMMAND make install
  TEST_COMMAND "")

# nd100-ld, nd100-dump, nd100-dis and nd100-libc. libc is compiled with the assembler and
# compiler built above, so this one comes after them.
ExternalProject_Add(tc_nd100_tools
  DEPENDS tc_nd100_as tc_nd100_pcc
  DOWNLOAD_COMMAND ${CMAKE_COMMAND} -E copy_directory ${TC_SRC}/nd100-tools <SOURCE_DIR>
  SOURCE_DIR ${TC_WORK}/nd100-tools
  BUILD_IN_SOURCE 1
  CONFIGURE_COMMAND ""
  BUILD_COMMAND make ND100_TOOLCHAIN=source
    ND100_CPP=${TC_PREFIX}/libexec/nd100-nd-bsd-cpp
    ND100_CC=${TC_PREFIX}/libexec/nd100-nd-bsd-ccom
    ND100_AS=${TC_PREFIX}/bin/nd100-as
  INSTALL_COMMAND make install PREFIX=${TC_PREFIX} ND100_TOOLCHAIN=source
    ND100_CPP=${TC_PREFIX}/libexec/nd100-nd-bsd-cpp
    ND100_CC=${TC_PREFIX}/libexec/nd100-nd-bsd-ccom
    ND100_AS=${TC_PREFIX}/bin/nd100-as
  TEST_COMMAND "")

# ND-500 compiler, assembler, linker and tools.
ExternalProject_Add(tc_pcc_nd500
  DOWNLOAD_COMMAND ${CMAKE_COMMAND} -E copy_directory ${TC_SRC}/pcc-nd500 <SOURCE_DIR>
  SOURCE_DIR ${TC_WORK}/pcc-nd500
  BUILD_IN_SOURCE 1
  CONFIGURE_COMMAND ""
  BUILD_COMMAND make
  INSTALL_COMMAND make install PREFIX=${TC_PREFIX}
  TEST_COMMAND "")

add_custom_target(toolchain ALL DEPENDS tc_nd100_as tc_nd100_pcc tc_nd100_tools tc_pcc_nd500)

install(DIRECTORY ${TC_PREFIX}/ DESTINATION . USE_SOURCE_PERMISSIONS)
