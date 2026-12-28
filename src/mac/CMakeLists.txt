# The MAC assembler (ND-100 style text, the NORD-10 MAC of 1978) and its unit tests.
# The same sources as the Makefile next to this file; that Makefile is what the TSS
# repository calls, this file is the nd-lang build. Keep the two source lists equal.
#
# The root CMakeLists.txt sets C99 and -Wall -Wextra -Wpedantic -Werror for every target.

set(MAC_CORE_SRC
    src/mac_symtab.c
    src/mac_expr.c
    src/mac_macro.c
    src/mac_cmd.c
    src/mac_stmt.c
    src/mac_api.c
    src/mac_bpun.c
    src/mac_brf.c
    src/mac_permsym.c)   # GENERATED from the real MAC.BPUN - do not hand-edit

add_library(maccore STATIC ${MAC_CORE_SRC})
target_include_directories(maccore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# The command line driver: `mac`.
add_executable(mac src/main.c)
target_link_libraries(mac PRIVATE maccore)

# The unit tests. They write scratch files mac_test_* into the
# current directory and remove them again, so they run in their own binary directory.
add_executable(mac_unit_tests tests/test_mac.c)
target_link_libraries(mac_unit_tests PRIVATE maccore)
add_test(NAME mac_unit COMMAND mac_unit_tests WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

# The BRF output (-B) against the objects of the real MAC: 622 pairs of MAC text and BRF in tests/npl/probes (docs/npl/brf-output.md).
add_executable(mac_brf_tests tests/test_brf.c)
target_link_libraries(mac_brf_tests PRIVATE maccore)
add_test(NAME mac_brf COMMAND mac_brf_tests ${CMAKE_SOURCE_DIR}/tests/npl/probes WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
# Location lines (N/, *N/, NAME/, *-1@-12+1@12/): 18 MAC texts and the BRF the real MAC made of each (tests/mac/origin/MANIFEST).
add_test(NAME mac_brf_origin COMMAND mac_brf_tests ${CMAKE_SOURCE_DIR}/tests/mac/origin 18 WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
# Displacement range, the local symbol table and )KILL of a permanent symbol: 63 MAC texts, the BRF and the diagnostic count of the real MAC
# (tests/mac/range/MANIFEST).
add_test(NAME mac_brf_range COMMAND mac_brf_tests ${CMAKE_SOURCE_DIR}/tests/mac/range 63 WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
# Literals and the )FILL pool (a cell per use, or one shared cell): 20 MAC texts and the BRF of the real MAC
# (tests/mac/literal/MANIFEST).
add_test(NAME mac_brf_literal COMMAND mac_brf_tests ${CMAKE_SOURCE_DIR}/tests/mac/literal 20 WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
# Library marks as statements ("P1; SAA 1 ;", a mark after a ';', -NAME) and )KILL in a false region: 9 MAC texts and the BRF
# of the real MAC (tests/mac/mark/MANIFEST).
add_test(NAME mac_brf_mark COMMAND mac_brf_tests ${CMAKE_SOURCE_DIR}/tests/mac/mark 9 WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
# A statement that holds only labels ("NAME," alone) puts a word 000000, two labels on one line, a label defined twice: 20 MAC texts, the BRF and the diagnostic count
# of the real MAC (tests/mac/label/MANIFEST).
add_test(NAME mac_brf_label COMMAND mac_brf_tests ${CMAKE_SOURCE_DIR}/tests/mac/label 20 WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
# Macros ()MCDEF: a parameter with a blank or the line end after it), '*' inside an expression and the rebuilt L07 build-file
# macros: 25 MAC texts and the BRF of the real MAC (tests/mac/macro/MANIFEST).
add_test(NAME mac_brf_macro COMMAND mac_brf_tests ${CMAKE_SOURCE_DIR}/tests/mac/macro 25 WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
