# npl-lsp - the NPL language server. Plain C99. It uses the NPL compiler library (src/npl) for everything it knows about NPL,
# and two libraries that have no language in them: the JSON reader and writer (plancjson) and the frame reader (lspframe),
# both from src/lsp. Nothing of the PLANC server is shared. What it does: src/npl_lsp/npl_lsp.h, docs/npl/diagnostics.md.

# Everything but main() is a library, so that the unit tests can call it.
add_library(npllsp STATIC npl_lsp.c)
target_include_directories(npllsp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(npllsp PUBLIC npl plancjson lspframe)

add_executable(npl-lsp main.c)
target_link_libraries(npl-lsp PRIVATE npllsp)

# The unit tests of the server: they call npl_lsp_handle with strings and start no process (run by ctest).
add_executable(npl_lsp_tests ${CMAKE_SOURCE_DIR}/tests/npl/test_lsp.c)
target_link_libraries(npl_lsp_tests PRIVATE npllsp)
add_test(NAME npl_lsp_unit COMMAND npl_lsp_tests)
