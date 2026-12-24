if(NOT DEFINED INPUT_LIST_FILE)
    message(FATAL_ERROR "INPUT_LIST_FILE is not defined")
endif()

if(NOT DEFINED OUTPUT_HEADER_FILE)
    message(FATAL_ERROR "OUTPUT_HEADER_FILE is not defined")
endif()

file(READ "${INPUT_LIST_FILE}" _content)
string(REPLACE "\r" "" _content "${_content}")
string(REPLACE "\n" "" _content "${_content}")

set(_headers "${_content}")

set(_header_content "#ifndef __PARSER_HEADER_H__\n")
string(APPEND _header_content "#define __PARSER_HEADER_H__\n\n")

foreach(_h IN LISTS _headers)
    if(_h STREQUAL "")
        continue()
    endif()
    string(REPLACE "\\" "/" _h "${_h}")
    string(APPEND _header_content "#include \"${_h}\"\n")
endforeach()

string(APPEND _header_content "\n#endif\n")

set(_tmp_header "${OUTPUT_HEADER_FILE}.tmp")
file(WRITE "${_tmp_header}" "${_header_content}")
configure_file("${_tmp_header}" "${OUTPUT_HEADER_FILE}" COPYONLY)
file(REMOVE "${_tmp_header}")

