# bytes_nd500 - the bytes our compiler makes for the ND-500, compared with the bytes the
# real PLANC-500 G made for the same source (tests/bytes/golden, written by the oracle).
#
# It needs the nd500-as assembler (on the PATH, or named by ND500_AS), which is not in this
# repository. Without it the program prints NOT RUN and exits with 77, which ctest shows as
# "Skipped" - not as passed.
# The paths below are those of this build; they are passed in so that none is written
# into a source file.
add_executable(bytes_nd500 bytes_nd500.c)
target_link_libraries(bytes_nd500 PRIVATE ndlinklib)
add_dependencies(bytes_nd500 planc_driver)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/work")
target_compile_definitions(bytes_nd500 PRIVATE
  BYTES_PLANCC="$<TARGET_FILE:planc_driver>"
  BYTES_PROBE_DIR="${CMAKE_SOURCE_DIR}/tests/oracle"
  BYTES_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
  BYTES_BUGS_FILE="${CMAKE_SOURCE_DIR}/docs/BUGS.md"
  BYTES_NDCHAT_DIR="${CMAKE_SOURCE_DIR}/tests/corpus/ndchat"
  BYTES_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/work")
add_test(NAME bytes_nd500 COMMAND bytes_nd500)
set_tests_properties(bytes_nd500 PROPERTIES SKIP_RETURN_CODE 77)

# bytes_nd500_lengths - the instruction lengths the jump pass of the ND-500 back end counts
# (src/planc/be-nd500/jumps.c), held against the address nd500-as gives every label of every
# probe of the two lists above. It needs nd500-as and nd500-dump (PATH, or ND500_AS and
# ND500_DUMP); without them it prints NOT RUN and exits with 77.
add_executable(lengths_nd500 lengths_nd500.c)
target_link_libraries(lengths_nd500 PRIVATE plancbe500)
add_dependencies(lengths_nd500 planc_driver)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/work-lengths")
target_compile_definitions(lengths_nd500 PRIVATE
  BYTES_PLANCC="$<TARGET_FILE:planc_driver>"
  BYTES_PROBE_DIR="${CMAKE_SOURCE_DIR}/tests/oracle"
  BYTES_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
  BYTES_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/work-lengths")
add_test(NAME bytes_nd500_lengths COMMAND lengths_nd500)
set_tests_properties(bytes_nd500_lengths PROPERTIES SKIP_RETURN_CODE 77)

# domains_nd500 - the WHOLE domain file our whole chain makes (planc, nd500-as, the loader
# of ndlink, the real libraries) against the file the real chain made (PLANC-500 G and ND
# Linker B01), for every probe of MATCH and the links of tests/bytes/DOMAINS. It needs
# nd500-as and NDLINK_PLANC_LIB (and NDLINK_MON_LIB, NDLINK_XMP_LIB, NDLINK_SCREEN_LIB,
# NDLINK_VTM_LIB for the domains that had those libraries); without them it prints NOT RUN
# and exits with 77.
add_executable(domains_nd500 domains_nd500.c)
target_link_libraries(domains_nd500 PRIVATE ndlinklib)
target_include_directories(domains_nd500 PRIVATE ${CMAKE_SOURCE_DIR}/src/ndtools/ndlink/tests)
add_dependencies(domains_nd500 planc_driver)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/work-domains" "${CMAKE_CURRENT_BINARY_DIR}/work-domains-nrf")
target_compile_definitions(domains_nd500 PRIVATE
  DOMAINS_PLANCC="$<TARGET_FILE:planc_driver>"
  DOMAINS_TESTS_DIR="${CMAKE_SOURCE_DIR}/tests"
  DOMAINS_INCLUDE_DIR="${CMAKE_SOURCE_DIR}/tests/corpus/include"
  DOMAINS_BUGS_FILE="${CMAKE_SOURCE_DIR}/docs/BUGS.md"
  DOMAINS_WORK_DIR="${CMAKE_CURRENT_BINARY_DIR}/work-domains")
add_test(NAME domains_nd500 COMMAND domains_nd500)
set_tests_properties(domains_nd500 PROPERTIES SKIP_RETURN_CODE 77)

# domains_nd500_via_nrf - the same test, but every object of ours goes through the converter
# to NRF (ndlink --emit-nrf, src/ndtools/ndlink/emitnrf.c) and the loader reads the NRF module. The
# domain must be the real file all the same, with the same open list.
add_test(NAME domains_nd500_via_nrf COMMAND domains_nd500)
set_tests_properties(domains_nd500_via_nrf PROPERTIES SKIP_RETURN_CODE 77
  ENVIRONMENT "DOMAINS_VIA_NRF=1")
