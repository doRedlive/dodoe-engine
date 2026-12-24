get_filename_component(_PRECOMPILE_DIR "${CMAKE_CURRENT_LIST_DIR}" DIRECTORY)
get_filename_component(_ENGINE_DIR "${_PRECOMPILE_DIR}" DIRECTORY)
set(PRECOMPILE_TOOLS_PATH "${_ENGINE_DIR}/bin")
set(DODOE_PRECOMPILE_PARAMS_PATH "${PRECOMPILE_TOOLS_PATH}/precompile.json")

if (NOT DEFINED DODOE_RUNTIME_HEADS)
    set(DODOE_RUNTIME_HEADS "")
endif()
if (NOT DEFINED DODOE_EDITOR_HEADS)
    set(DODOE_EDITOR_HEADS "")
endif()

set(_DODOE_PRECOMPILE_HEADS "")
foreach(_h IN LISTS DODOE_RUNTIME_HEADS DODOE_EDITOR_HEADS)
    if (NOT _h STREQUAL "")
        list(APPEND _DODOE_PRECOMPILE_HEADS "${_h}")
    endif()
endforeach()
list(REMOVE_DUPLICATES _DODOE_PRECOMPILE_HEADS)
list(JOIN _DODOE_PRECOMPILE_HEADS ";" _DODOE_PRECOMPILE_HEADS_JOINED)
file(WRITE "${DODOE_PRECOMPILE_PARAMS_PATH}" "${_DODOE_PRECOMPILE_HEADS_JOINED}")

#
# use wine for linux
if (CMAKE_HOST_WIN32)
    set(PRECOMPILE_PRE_EXE)
	set(PRECOMPILE_PARSER ${PRECOMPILE_TOOLS_PATH}/DodoeParser.exe)
    set(sys_include "*") 
elseif(${CMAKE_HOST_SYSTEM_NAME} STREQUAL "Linux" )
    set(PRECOMPILE_PRE_EXE)
	set(PRECOMPILE_PARSER ${PRECOMPILE_TOOLS_PATH}/DodoeParser)
    set(sys_include "/usr/include/c++/9/") 
    #execute_process(COMMAND chmod a+x ${PRECOMPILE_PARSER} WORKING_DIRECTORY ${PRECOMPILE_TOOLS_PATH})
elseif(CMAKE_HOST_APPLE)
    find_program(XCRUN_EXECUTABLE xcrun)
    if(NOT XCRUN_EXECUTABLE)
      message(FATAL_ERROR "xcrun not found!!!")
    endif()

    execute_process(
      COMMAND ${XCRUN_EXECUTABLE} --sdk macosx --show-sdk-platform-path
      OUTPUT_VARIABLE osx_sdk_platform_path_test
      OUTPUT_STRIP_TRAILING_WHITESPACE
    )

    set(PRECOMPILE_PRE_EXE)
	set(PRECOMPILE_PARSER ${PRECOMPILE_TOOLS_PATH}/DodoeParser)
    set(sys_include "${osx_sdk_platform_path_test}/../../Toolchains/XcodeDefault.xctoolchain/usr/include/c++/v1") 
endif()

set (PARSER_INPUT ${CMAKE_BINARY_DIR}/parser_header.h)
### BUILDING ====================================================================================
set(PRECOMPILE_TARGET "DodoePreCompile")

file(GLOB_RECURSE DODOE_CODEGEN_INPUTS CONFIGURE_DEPENDS
    "${ENGINE_ROOT_DIR}/src/*.h"
    "${ENGINE_ROOT_DIR}/src/*.hpp"
    "${ENGINE_ROOT_DIR}/src/*.cpp"
    "${ENGINE_ROOT_DIR}/src/*.c"
)
list(FILTER DODOE_CODEGEN_INPUTS EXCLUDE REGEX "[\\\\/]_generated[\\\\/]|[\\\\/]3rd_party[\\\\/]")

file(GLOB DODOE_CODEGEN_TEMPLATES CONFIGURE_DEPENDS
    "${_ENGINE_DIR}/template/*.mustache"
)

set(DODOE_CODEGEN_STAMP "${CMAKE_BINARY_DIR}/dodoe_codegen.stamp")
set(DODOE_CODEGEN_INPUTS_MANIFEST "${CMAKE_BINARY_DIR}/dodoe_codegen_inputs.txt")

set(_dodoe_codegen_deps
    ${DODOE_CODEGEN_INPUTS}
    ${DODOE_CODEGEN_TEMPLATES}
    "${DODOE_PRECOMPILE_PARAMS_PATH}"
)
if(EXISTS "${PRECOMPILE_PARSER}")
    list(APPEND _dodoe_codegen_deps "${PRECOMPILE_PARSER}")
endif()

file(WRITE "${DODOE_CODEGEN_INPUTS_MANIFEST}.tmp" "${_dodoe_codegen_deps}")
configure_file("${DODOE_CODEGEN_INPUTS_MANIFEST}.tmp" "${DODOE_CODEGEN_INPUTS_MANIFEST}" COPYONLY)
file(REMOVE "${DODOE_CODEGEN_INPUTS_MANIFEST}.tmp")
list(APPEND _dodoe_codegen_deps "${DODOE_CODEGEN_INPUTS_MANIFEST}")

add_custom_command(
    OUTPUT "${DODOE_CODEGEN_STAMP}"
    COMMAND
        ${CMAKE_COMMAND} "-DINPUT_LIST_FILE=${DODOE_PRECOMPILE_PARAMS_PATH}" "-DOUTPUT_HEADER_FILE=${PARSER_INPUT}" -P "${CMAKE_CURRENT_SOURCE_DIR}/src/precompile/generate_parser_header.cmake"
    COMMAND
        ${PRECOMPILE_PARSER} "*" "${PARSER_INPUT}" "${ENGINE_ROOT_DIR}/src" ${sys_include} "DODOE" 0
    COMMAND
        ${CMAKE_COMMAND} "-DTARGET_FILE=${ENGINE_ROOT_DIR}/src/scriptcore/Source/NativeCalls.cs" "-DGENERATED_FILE=${ENGINE_ROOT_DIR}/src/_generated/script/NativeBindings.generated.cs" -DSTART_MARKER=NATIVE_BINDINGS_GENERATED_START -DEND_MARKER=NATIVE_BINDINGS_GENERATED_END -P "${CMAKE_CURRENT_SOURCE_DIR}/src/precompile/splice_generated.cmake"
    COMMAND
        ${CMAKE_COMMAND} "-DTARGET_FILE=${ENGINE_ROOT_DIR}/src/runtime/function/script/script_glue.cpp" "-DGENERATED_FILE=${ENGINE_ROOT_DIR}/src/_generated/script/script_glue_bindings.generated.h" -DSTART_MARKER=NATIVE_BINDINGS_GENERATED_START -DEND_MARKER=NATIVE_BINDINGS_GENERATED_END -P "${CMAKE_CURRENT_SOURCE_DIR}/src/precompile/splice_generated.cmake"
    COMMAND ${CMAKE_COMMAND} -E touch "${DODOE_CODEGEN_STAMP}"
    DEPENDS ${_dodoe_codegen_deps}
    COMMENT "Running Dodoe codegen (reflection/script bindings)"
    VERBATIM
)

add_custom_target(${PRECOMPILE_TARGET} ALL DEPENDS "${DODOE_CODEGEN_STAMP}")
