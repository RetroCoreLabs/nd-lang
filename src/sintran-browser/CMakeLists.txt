# sintran-browser: data for the SINTRAN kernel browser page (NDInsight MkDocs site).
# Plain C99. Uses the ND-100 disassembler of the toolchain folder (toolchain/nd100/nd100-tools,
# nd100-dis/decode.c, MIT) and cJSON from the ndmonlib submodule.
# Page: docs/guide/tool-sintran-browser.md.

set(ND100_DIS_DIR ${CMAKE_SOURCE_DIR}/toolchain/nd100/nd100-tools/nd100-dis)
add_library(nd100dis STATIC ${ND100_DIS_DIR}/decode.c)
target_include_directories(nd100dis PUBLIC ${ND100_DIS_DIR})

add_library(sbrowse STATIC
  kb_input.c
  kb_yaml.c
  kb_flow.c
  kb_build.c
  kb_system.c
  $<TARGET_OBJECTS:cjson_objects>
)
target_include_directories(sbrowse PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/external/ndmonlib/external/cJSON)
target_link_libraries(sbrowse PUBLIC nd100dis)

add_executable(sintran-browser main.c)
target_link_libraries(sintran-browser PRIVATE sbrowse)

# Unit tests: small fixtures cut from the real carved images (tests/sintran-browser).
add_executable(sintran_browser_tests tests/test_kb.c)
target_link_libraries(sintran_browser_tests PRIVATE sbrowse)
target_include_directories(sintran_browser_tests PRIVATE ${CMAKE_SOURCE_DIR}/tests/unit)
target_compile_definitions(sintran_browser_tests PRIVATE
  KB_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/tests/sintran-browser")
add_test(NAME sintran_browser_unit COMMAND sintran_browser_tests)
