# planc-lint - the command-line linter. Plain C99, nothing but the C library and the
# front end library (through planc.h only). What it does: docs/tools/lint-rules.md.
# Rule: no file here may include a header of src/fe other than planc.h. The linter and
# the language server see the front end as any other user of the library does; what
# they still lack from it is listed in docs/tools/needed-from-front-end.md.

# Everything but main() is a library: the language server and the unit tests use it too.
# (plancjson, the JSON writer and the text buffer, is made in src/lsp.)
add_library(planclint STATIC
  tool_files.c
  lint.c
  planc_lint.c
)
target_include_directories(planclint PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(planclint PUBLIC plancfe plancjson)

add_executable(planc-lint main.c)
target_link_libraries(planc-lint PRIVATE planclint)
