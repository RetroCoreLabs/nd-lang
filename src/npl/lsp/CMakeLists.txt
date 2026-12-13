# The NPL language server, the editor mode of the npl program (npl --lsp). Plain C99. It uses the NPL compiler library
# (nplcore, src/npl/compiler) for everything it knows about NPL, and two libraries that have no language in them: the JSON reader
# and writer (plancjson) and the frame reader (lspframe), both from src/planc/lsp. Nothing of the PLANC server is shared.
# What it does: src/npl/lsp/npl_lsp.h, docs/npl/diagnostics.md.

# A library: the npl program (root CMakeLists.txt) links it, and so do the unit tests.
add_library(npllsp STATIC npl_lsp.c)
target_include_directories(npllsp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(npllsp PUBLIC nplcore plancjson lspframe)

# The unit tests of the server: they call npl_lsp_handle with strings and start no process (run by ctest).
add_executable(npl_lsp_tests ${CMAKE_SOURCE_DIR}/tests/npl/test_lsp.c)
target_link_libraries(npl_lsp_tests PRIVATE npllsp)
add_test(NAME npl_lsp_unit COMMAND npl_lsp_tests)
