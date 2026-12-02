cmake_minimum_required(VERSION 3.23)

set(PX_PROJECT_DIR "${CMAKE_CURRENT_SOURCE_DIR}" CACHE PATH "User project folder (contains Scripts/)")
set(PX_PROJECT_NAME "MyGame" CACHE STRING "Solution / project name")

get_filename_component(PX_PROJECT_DIR "${PX_PROJECT_DIR}" ABSOLUTE)
set(PX_SCRIPTS_DIR "${PX_PROJECT_DIR}/Scripts")

if(NOT EXISTS "${PX_SCRIPTS_DIR}")
    file(MAKE_DIRECTORY "${PX_SCRIPTS_DIR}")
endif()

option(PX_BUILD_DLL "Build scripts as a DLL" OFF)
set(PX_ENGINE_DIR "" CACHE PATH "Engine source root (static mode only)")
set(PX_LIBRARY "" CACHE FILEPATH "Paradox.lib / libParadox.so the editor runs (editor mode)")
set(PX_EXPORT_FILE "" CACHE FILEPATH "ParadoxExport.cmake generated next to Paradox.lib (editor mode)")
if(NOT PX_EXPORT_FILE OR NOT EXISTS "${PX_EXPORT_FILE}")
    message(FATAL_ERROR "PX_EXPORT_FILE is missing or invalid: '${PX_EXPORT_FILE}'")
endif()
include("${PX_EXPORT_FILE}")

project(${PX_PROJECT_NAME} LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_CONFIGURATION_TYPES "Debug;Release;Dist" CACHE STRING "" FORCE)
elseif(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

set(CMAKE_CXX_FLAGS_DIST "${CMAKE_CXX_FLAGS_RELEASE}")
set(CMAKE_MODULE_LINKER_FLAGS_DIST "${CMAKE_MODULE_LINKER_FLAGS_RELEASE}")

set(CMAKE_SUPPRESS_REGENERATION true)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT ScriptModule)

set(OUTPUT_DIR "$<CONFIG>-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/${OUTPUT_DIR}/$<TARGET_PROPERTY:NAME>")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/${OUTPUT_DIR}/$<TARGET_PROPERTY:NAME>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/${OUTPUT_DIR}/$<TARGET_PROPERTY:NAME>")

file(GLOB_RECURSE SCRIPT_SOURCES CONFIGURE_DEPENDS
    "${PX_SCRIPTS_DIR}/*.cpp"
    "${PX_SCRIPTS_DIR}/*.h"
    "${PX_SCRIPTS_DIR}/*.hpp"
)

source_group(TREE "${PX_SCRIPTS_DIR}" PREFIX "Scripts" FILES ${SCRIPT_SOURCES})

if(PX_BUILD_DLL)
    if(PX_ENGINE_DIR)
        add_subdirectory("${PX_ENGINE_DIR}" "${CMAKE_BINARY_DIR}/engine")
    endif()
    add_library(ScriptModule STATIC ${SCRIPT_SOURCES})
else()
    if(NOT PX_LIBRARY OR NOT EXISTS "${PX_LIBRARY}")
        message(FATAL_ERROR "PX_LIBRARY is missing or invalid: '${PX_LIBRARY}'")
    endif()

    add_library(Paradox UNKNOWN IMPORTED)
    set_target_properties(Paradox PROPERTIES
        IMPORTED_LOCATION                "${PX_LIBRARY}"
        IMPORTED_LOCATION_DEBUG          "${PX_LIBRARY}"
        IMPORTED_LOCATION_RELEASE        "${PX_LIBRARY}"
        IMPORTED_LOCATION_DIST           "${PX_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES    "${PX_INCLUDE_DIR}"
        INTERFACE_COMPILE_DEFINITIONS    "${PX_DEFINITIONS}"
    )

    add_library(ScriptModule MODULE ${SCRIPT_SOURCES})
    set_target_properties(ScriptModule PROPERTIES
        PREFIX ""
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
    )
endif()

target_include_directories(ScriptModule PRIVATE "${PX_SCRIPTS_DIR}")
target_link_libraries(ScriptModule PRIVATE Paradox)

add_custom_command(TARGET ScriptModule PRE_BUILD
    COMMAND "${CMAKE_COMMAND}" "${CMAKE_BINARY_DIR}"
    COMMENT "Refreshing CMake project files from Scripts/"
)

if(MSVC)
    add_custom_command(TARGET ScriptModule PRE_BUILD
        COMMAND ${CMAKE_COMMAND} -E echo "PX_BIN_PATH=$<TARGET_FILE:ScriptModule>"
    )
elseif(COMMAND px_print_bin_path)
    px_print_bin_path(ScriptModule)
endif()

target_compile_definitions(ScriptModule PRIVATE
    $<$<CONFIG:Debug>:PX_DEBUG>
    $<$<CONFIG:Release>:PX_RELEASE>
    $<$<CONFIG:Dist>:PX_DIST>
)

if(MSVC)
    target_compile_options(ScriptModule PRIVATE
        /MP
        /utf-8
        $<$<CONFIG:Release>:/O2>
        $<$<CONFIG:Dist>:/O2>
    )
else()
    target_compile_options(ScriptModule PRIVATE
        $<$<CONFIG:Release>:-O2>
        $<$<CONFIG:Dist>:-O2>
    )
endif()