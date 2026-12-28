# Runtime UI needs the scalable outline drivers and grayscale rasterizer.
if(NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/freetype/CMakeLists.txt")
    message(FATAL_ERROR "Missing FreeType. Run git submodule update --init engine/external/freetype")
endif()

foreach(dependency ZLIB BZIP2 PNG HARFBUZZ BROTLI HVF)
    set(FT_DISABLE_${dependency} ON)
endforeach()
add_subdirectory(freetype EXCLUDE_FROM_ALL)
set_target_properties(freetype PROPERTIES
    FOLDER "${external_folder}/freetype"
    POSITION_INDEPENDENT_CODE ON)
