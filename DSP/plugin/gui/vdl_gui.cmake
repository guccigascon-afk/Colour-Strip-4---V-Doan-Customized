# vdl_gui.cmake - attach the VDL skin GUI to an already assembled JUCE product.
# In the product's CMakeLists.txt, after juce_add_plugin(<target> ...):
#     include(gui/vdl_gui.cmake)
#     vdl_gui_attach(<target>)                 # skin folder defaults to ${CMAKE_CURRENT_SOURCE_DIR}/skin
# No skin/skin.json (or position.txt) -> nothing is attached, the product keeps its generic editor.
# Debug builds: the editor reads skin/ from disk and reloads when a file changes (set env VDL_SKIN_EMBEDDED=1 to use the embedded copy).
# skin/position.txt present -> gui/position_to_skin.py (Python 3) runs at configure time; any error stops the configure.
function(vdl_gui_attach target)
    cmake_parse_arguments(A "" "SKIN_DIR" "" ${ARGN})
    if(NOT A_SKIN_DIR)
        set(A_SKIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/skin")
    endif()
    set(kit "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")

    if(EXISTS "${A_SKIN_DIR}/position.txt")
        find_package(Python3 QUIET COMPONENTS Interpreter)
        if(NOT Python3_FOUND)
            message(FATAL_ERROR "vdl_gui: ${A_SKIN_DIR}/position.txt needs Python 3 to build skin.json")
        endif()
        execute_process(COMMAND "${Python3_EXECUTABLE}" "${kit}/position_to_skin.py" "${A_SKIN_DIR}"
                        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
        if(NOT rc EQUAL 0)
            message(FATAL_ERROR "vdl_gui: skin error(s):\n${out}${err}")
        endif()
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${A_SKIN_DIR}/position.txt")
    endif()

    if(NOT EXISTS "${A_SKIN_DIR}/skin.json" OR NOT EXISTS "${A_SKIN_DIR}/skin.files")
        message(STATUS "vdl_gui: no skin in ${A_SKIN_DIR} - generic editor")
        return()
    endif()

    file(STRINGS "${A_SKIN_DIR}/skin.files" names)
    foreach(n IN LISTS names)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${A_SKIN_DIR}/${n}")
    endforeach()
    set(zip "${CMAKE_CURRENT_BINARY_DIR}/vdl_skin.zip")
    file(REMOVE "${zip}")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${zip}" --format=zip -- ${names}
                    WORKING_DIRECTORY "${A_SKIN_DIR}" RESULT_VARIABLE zrc ERROR_VARIABLE zerr)
    if(NOT zrc EQUAL 0 OR NOT EXISTS "${zip}")
        message(FATAL_ERROR "vdl_gui: cannot create skin zip: ${zerr}")
    endif()

    juce_add_binary_data(${target}_SkinData NAMESPACE VdlSkinData HEADER_NAME VdlSkinData.h SOURCES "${zip}")
    target_sources(${target} PRIVATE "${kit}/NebulaSkin.cpp" "${kit}/NebulaSkin.h")
    target_include_directories(${target} PRIVATE "${kit}")
    target_link_libraries(${target} PRIVATE ${target}_SkinData)
    target_compile_definitions(${target} PRIVATE VDL_HAS_SKIN=1)
    # Debug builds read the skin from the source folder and hot-reload it (code is #if JUCE_DEBUG, never in Release).
    get_filename_component(vdl_live_dir "${A_SKIN_DIR}" ABSOLUTE)
    get_filename_component(vdl_live_parser "${kit}/position_to_skin.py" ABSOLUTE)
    target_compile_definitions(${target} PRIVATE "VDL_SKIN_LIVE_DIR=\"${vdl_live_dir}\"" "VDL_SKIN_PARSER=\"${vdl_live_parser}\"")
    message(STATUS "vdl_gui: skin attached (${A_SKIN_DIR})")
endfunction()
