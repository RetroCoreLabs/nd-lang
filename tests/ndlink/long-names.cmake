# long-names.cmake - the list of undefined entries that ndlink prints for a reference to a
# name of 16 to 70 letters is the list ND Linker B01 printed (docs/ndlink/measurements.md
# section 14, BUGS.md A11).
#
#   cmake -DNDLINK=<ndlink> -DORDER=<tests/ndlink/order> -DOUT=<scratch folder> -P long-names.cmake
#
# For each LONGn the objects LONGn.NRF is linked with ndlink and the text from the line
# "Undefined entries" to the end of what ndlink prints on its standard output must be the
# file LONGn.list, which holds what the real linker printed for the same file (raw, with
# its blanks).
set(failed 0)
foreach(n 16 17 18 19 24 58 59 70)
  execute_process(
    COMMAND ${NDLINK} --table-segment 2 --file-segment 3 -o ${OUT}/long${n}.dom
            ${ORDER}/LONG${n}.NRF
    OUTPUT_VARIABLE text
    ERROR_VARIABLE errors
    RESULT_VARIABLE rc)
  # status 2 means: written, with undefined names (main.c)
  if(NOT rc EQUAL 2)
    message(SEND_ERROR "LONG${n}: ndlink gave status ${rc}: ${errors}")
    set(failed 1)
  endif()
  string(FIND "${text}" "Undefined entries" start)
  if(start LESS 0)
    message(SEND_ERROR "LONG${n}: no list in the output: ${text}")
    set(failed 1)
  else()
    string(SUBSTRING "${text}" ${start} -1 got)
    # ndlink says what it wrote on the same stream, behind the list
    string(FIND "${got}" "ndlink:" cut)
    if(NOT cut LESS 0)
      string(SUBSTRING "${got}" 0 ${cut} got)
    endif()
    file(READ ${ORDER}/LONG${n}.list want)
    if(NOT got STREQUAL want)
      message(SEND_ERROR "LONG${n}: the list differs.\n--- ndlink:\n${got}--- real linker:\n${want}")
      set(failed 1)
    endif()
  endif()
endforeach()
if(failed)
  message(FATAL_ERROR "ndlink_long_names failed")
endif()
