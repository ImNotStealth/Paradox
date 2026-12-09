cmake_minimum_required(VERSION 3.23)

set(PX_PROJECT_DIR "${CMAKE_CURRENT_SOURCE_DIR}" CACHE PATH "Project root folder")
set(PX_PROJECT_NAME "UnnamedProject" CACHE STRING "Project name")

get_filename_component(PX_PROJECT_DIR "${PX_PROJECT_DIR}" ABSOLUTE)
set(PX_SCRIPTS_DIR "${PX_PROJECT_DIR}/Scripts")

if(NOT EXISTS "${PX_SCRIPTS_DIR}")
    file(MAKE_DIRECTORY "${PX_SCRIPTS_DIR}")
endif()

option(PX_BUILD_DLL "Build scripts as a DLL" OFF)
set(PX_ENGINE_DIR "" CACHE PATH "Engine source root (static mode only)")
set(PX_EXPORT_FILE "" CACHE FILEPATH "Path to ParadoxTargets.cmake")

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
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT ${PX_PROJECT_NAME})

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}/bin>")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}/bin>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}/bin>")

file(GLOB_RECURSE SCRIPT_SOURCES CONFIGURE_DEPENDS
    "${PX_SCRIPTS_DIR}/*.cpp"
    "${PX_SCRIPTS_DIR}/*.h"
    "${PX_SCRIPTS_DIR}/*.hpp"
)

if(NOT SCRIPT_SOURCES)
    set(_px_stub "${PX_SCRIPTS_DIR}/EmptyScript.cpp")
    if(NOT EXISTS "${_px_stub}")
        file(WRITE "${_px_stub}" "// This file was generated as no scripts were found. Once you have added scripts, you can remove this file.\n")
    endif()
    set(SCRIPT_SOURCES "${_px_stub}")
endif()

source_group(TREE "${PX_SCRIPTS_DIR}" PREFIX "Scripts" FILES ${SCRIPT_SOURCES})

if(PX_BUILD_DLL)
    add_library(${PX_PROJECT_NAME} STATIC ${SCRIPT_SOURCES})
else()
    if(NOT PX_EXPORT_FILE OR NOT EXISTS "${PX_EXPORT_FILE}")
        message(FATAL_ERROR "PX_EXPORT_FILE is missing or invalid: '${PX_EXPORT_FILE}'")
    endif()

    find_package(Threads REQUIRED)
    find_package(Vulkan QUIET)
    include("${PX_EXPORT_FILE}")

    add_library(${PX_PROJECT_NAME} MODULE ${SCRIPT_SOURCES})
    set_target_properties(${PX_PROJECT_NAME} PROPERTIES
        PREFIX ""
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
    )
endif()

target_include_directories(${PX_PROJECT_NAME} PRIVATE "${PX_SCRIPTS_DIR}")
target_link_libraries(${PX_PROJECT_NAME} PRIVATE Paradox)

add_custom_command(TARGET ${PX_PROJECT_NAME} PRE_BUILD
    COMMAND "${CMAKE_COMMAND}" "${CMAKE_BINARY_DIR}"
    COMMENT "Refreshing CMake project files from Scripts/"
)

if(MSVC)
    add_custom_command(TARGET ${PX_PROJECT_NAME} PRE_BUILD
        COMMAND ${CMAKE_COMMAND} -E echo "PX_BIN_PATH=$<TARGET_FILE:${PX_PROJECT_NAME}>"
    )
elseif(COMMAND px_print_bin_path)
    px_print_bin_path(${PX_PROJECT_NAME})
endif()

target_compile_definitions(${PX_PROJECT_NAME} PRIVATE
    $<$<CONFIG:Debug>:PX_DEBUG>
    $<$<CONFIG:Release>:PX_RELEASE>
    $<$<CONFIG:Dist>:PX_DIST>
)

if(MSVC)
    target_compile_options(${PX_PROJECT_NAME} PRIVATE
        /MP
        /utf-8
        $<$<CONFIG:Release>:/O2>
        $<$<CONFIG:Dist>:/O2>
    )
else()
    target_compile_options(${PX_PROJECT_NAME} PRIVATE
        $<$<CONFIG:Release>:-O2>
        $<$<CONFIG:Dist>:-O2>
    )
endif()