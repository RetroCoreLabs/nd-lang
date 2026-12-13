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
  DOWNLOAD_COMMAND ${CMAKE_COMMAND} -E copy_directory ${TC_SRC}/nd100/nd100-as <SOURCE_DIR>
  SOURCE_DIR ${TC_WORK}/nd100-as
  BUILD_IN_SOURCE 1
  CONFIGURE_COMMAND ""
  BUILD_COMMAND make -j${TC_JOBS}
  INSTALL_COMMAND make install PREFIX=${TC_PREFIX}
  TEST_COMMAND "")

# ND-100 C compiler (PCC). configure for the ND-100 target, installed into the prefix.
# After the compiler, `make test-objects` makes the objects the run-level tests of
# tests/nd100 link by name (fcret.o, the 377 stubs, the two leaf routines; nd100-pcc
# Makefile.in). They need nd100-as, so this comes after tc_nd100_as.
ExternalProject_Add(tc_nd100_pcc
  DEPENDS tc_nd100_as
  DOWNLOAD_COMMAND ${CMAKE_COMMAND} -E copy_directory ${TC_SRC}/nd100/nd100-pcc <SOURCE_DIR>
  SOURCE_DIR ${TC_WORK}/nd100-pcc
  BUILD_IN_SOURCE 1
  # --with-assembler/--with-linker: the driver otherwise runs nd100-nd-bsd-as and nd100-nd-bsd-ld,
  # names nothing installs; nd100-as and nd100-ld sit beside the driver in bin/, where it looks.
  CONFIGURE_COMMAND ./configure --target=nd100-nd-bsd --prefix=${TC_PREFIX}
    --with-assembler=nd100-as --with-linker=nd100-ld
  BUILD_COMMAND make -j${TC_JOBS}
    COMMAND make test-objects ND100_AS=${TC_PREFIX}/bin/nd100-as
  INSTALL_COMMAND make install
  TEST_COMMAND "")

# nd100-ld, nd100-dump, nd100-dis and nd100-libc. libc is compiled with the assembler and
# compiler built above, so this one comes after them.
ExternalProject_Add(tc_nd100_tools
  DEPENDS tc_nd100_as tc_nd100_pcc
  DOWNLOAD_COMMAND ${CMAKE_COMMAND} -E copy_directory ${TC_SRC}/nd100/nd100-tools <SOURCE_DIR>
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

# nd500-dis uses cJSON (#include <cjson/cJSON.h>, -lcjson). It is built here from the cJSON copy
# in the ndmonlib submodule and handed to the Makefile through gcc's C_INCLUDE_PATH and
# LIBRARY_PATH, so no system cJSON package is needed.
set(TC_CJSON_SRC ${CMAKE_SOURCE_DIR}/external/ndmonlib/external/cJSON)
set(TC_CJSON_DIR ${CMAKE_BINARY_DIR}/toolchain/cjson)
add_library(tc_cjson STATIC ${TC_CJSON_SRC}/cJSON.c)
set_target_properties(tc_cjson PROPERTIES OUTPUT_NAME cjson
  ARCHIVE_OUTPUT_DIRECTORY ${TC_CJSON_DIR}/lib)
file(MAKE_DIRECTORY ${TC_CJSON_DIR}/include/cjson)
configure_file(${TC_CJSON_SRC}/cJSON.h ${TC_CJSON_DIR}/include/cjson/cJSON.h COPYONLY)
set(TC_CJSON_ENV ${CMAKE_COMMAND} -E env C_INCLUDE_PATH=${TC_CJSON_DIR}/include
  LIBRARY_PATH=${TC_CJSON_DIR}/lib)

# ND-500 compiler, assembler, linker and tools.
ExternalProject_Add(tc_pcc_nd500
  DEPENDS tc_cjson
  DOWNLOAD_COMMAND ${CMAKE_COMMAND} -E copy_directory ${TC_SRC}/nd500/pcc-nd500 <SOURCE_DIR>
  SOURCE_DIR ${TC_WORK}/pcc-nd500
  BUILD_IN_SOURCE 1
  CONFIGURE_COMMAND ""
  BUILD_COMMAND ${TC_CJSON_ENV} make
  INSTALL_COMMAND ${TC_CJSON_ENV} make install PREFIX=${TC_PREFIX}
  TEST_COMMAND "")

add_custom_target(toolchain ALL DEPENDS tc_nd100_as tc_nd100_pcc tc_nd100_tools tc_pcc_nd500)

install(DIRECTORY ${TC_PREFIX}/ DESTINATION . USE_SOURCE_PERMISSIONS)
