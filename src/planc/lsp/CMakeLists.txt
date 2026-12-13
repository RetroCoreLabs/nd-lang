# The language server (planc --lsp). Plain C99, nothing but the C library, the front end
# library (through planc.h only) and the linter library. What it does: docs/tools/lsp-notes.md.

# The JSON reader and writer and the growing text buffer. Used by the linter too.
add_library(plancjson STATIC json.c)
target_include_directories(plancjson PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# The frame reader (Content-Length framing of the Language Server Protocol): no language in it. The NPL
# server (src/npl/lsp) links it too.
add_library(lspframe STATIC frame.c)
target_include_directories(lspframe PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# The server as a library: the unit tests call it, and the planc program
# (src/planc/driver/planc.c) runs it as "planc --lsp" through planc_lsp_serve (serve.c).
add_library(planclsp STATIC
  server.c
  serve.c
)
target_include_directories(planclsp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(planclsp PUBLIC planclint plancjson lspframe)

# Unit tests of the linter and the language server: one program, run by ctest.
# They call the functions with strings and start no process; the server has not been
# run inside an editor (docs/tools/lsp-notes.md section 4). The WebAssembly build of
# the plan (PLAN.md phase 8) is not made here or anywhere yet.
add_executable(tools_unit_tests
  ${CMAKE_SOURCE_DIR}/tests/tools/test_main.c
  ${CMAKE_SOURCE_DIR}/tests/tools/test_json.c
  ${CMAKE_SOURCE_DIR}/tests/tools/test_lint.c
  ${CMAKE_SOURCE_DIR}/tests/tools/test_frame.c
  ${CMAKE_SOURCE_DIR}/tests/tools/test_lsp.c
)
target_link_libraries(tools_unit_tests PRIVATE planclsp)
# Where the checked-in test programs are. Passed in by the build so that no path is
# written into a source file.
target_compile_definitions(tools_unit_tests PRIVATE
  TOOLS_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/tests")
add_test(NAME tools_unit COMMAND tools_unit_tests)
