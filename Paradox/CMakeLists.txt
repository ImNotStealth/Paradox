set(CMAKE_CXX_STANDARD 17)

set(PX_VERSION_MAJOR 0 CACHE INTERNAL "")
set(PX_VERSION_MINOR 1 CACHE INTERNAL "")
set(PX_VERSION_PATCH 0 CACHE INTERNAL "")
set(PX_VERSION_TWEAK 0 CACHE INTERNAL "")
set(PX_VERSION "${PX_VERSION_MAJOR}.${PX_VERSION_MINOR}.${PX_VERSION_PATCH}.${PX_VERSION_TWEAK}" CACHE INTERNAL "")

if (PX_BUILD_DLL)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
else()
    set(CMAKE_POSITION_INDEPENDENT_CODE OFF)
endif()

file(GLOB_RECURSE PARADOX_SOURCES
    "src/*.cpp"
    "src/*.h"
)

# Filter out every platform specific file, they'll be added back in based on options.
list(FILTER PARADOX_SOURCES EXCLUDE REGEX ".*/Paradox/Platform/.*")
list(FILTER PARADOX_SOURCES EXCLUDE REGEX ".*/Paradox/ImGui/.*")

if (PX_INCLUDE_VULKAN)
    message(STATUS "Paradox: Including Vulkan")
    file(GLOB_RECURSE VULKAN_SOURCES "src/Paradox/Platform/Vulkan/*.cpp" "src/Paradox/Platform/Vulkan/*.h")
    list(FILTER VULKAN_SOURCES EXCLUDE REGEX ".*VulkanImGuiRenderer\\.(cpp|h)$")
    list(APPEND PARADOX_SOURCES ${VULKAN_SOURCES})
endif()

if (PX_INCLUDE_OPENGL)
    message(STATUS "Paradox: Including OpenGL")
    file(GLOB_RECURSE OPENGL_SOURCES "src/Paradox/Platform/OpenGL/*.cpp" "src/Paradox/Platform/OpenGL/*.h")
    list(FILTER OPENGL_SOURCES EXCLUDE REGEX ".*OpenGLImGuiRenderer\\.(cpp|h)$")
    list(APPEND PARADOX_SOURCES ${OPENGL_SOURCES})
endif()

if (PX_INCLUDE_GLFW)
    message(STATUS "Paradox: Including GLFW")
    file(GLOB_RECURSE GLFW_SOURCES "src/Paradox/Platform/GLFW/*.cpp" "src/Paradox/Platform/GLFW/*.h")
    list(APPEND PARADOX_SOURCES ${GLFW_SOURCES})
endif()

if (PX_INCLUDE_IMGUI)
    message(STATUS "Paradox: Including ImGui")
    file(GLOB_RECURSE IMGUI_SOURCES "src/Paradox/ImGui/*.cpp" "src/Paradox/ImGui/*.h")
    list(APPEND PARADOX_SOURCES ${IMGUI_SOURCES})

    if (PX_INCLUDE_VULKAN)
        set(VULKAN_IMGUI_RENDERER "${CMAKE_CURRENT_SOURCE_DIR}/src/Paradox/Platform/Vulkan/VulkanImGuiRenderer")
        list(APPEND PARADOX_SOURCES "${VULKAN_IMGUI_RENDERER}.cpp" "${VULKAN_IMGUI_RENDERER}.h")
    endif()

    if (PX_INCLUDE_OPENGL)
        set(OPENGL_IMGUI_RENDERER "${CMAKE_CURRENT_SOURCE_DIR}/src/Paradox/Platform/OpenGL/OpenGLImGuiRenderer")
        list(APPEND PARADOX_SOURCES "${OPENGL_IMGUI_RENDERER}.cpp" "${OPENGL_IMGUI_RENDERER}.h")
    endif()
endif()

if (PX_INCLUDE_VITASDK)
    if (NOT CMAKE_HOST_UNIX)
        message(FATAL_ERROR "Paradox: Support for PS Vita is only available on Linux.")
    endif()
    
    message(STATUS "Paradox: Including VitaSDK")
    file(GLOB_RECURSE VITASDK_SOURCES "src/Paradox/Platform/Vita/*.cpp" "src/Paradox/Platform/Vita/*.h")
    list(APPEND PARADOX_SOURCES ${VITASDK_SOURCES})
endif()

if (MSVC)
    message(STATUS "Paradox: Using Windows")
    file(GLOB_RECURSE WIN_SOURCES "src/Paradox/Platform/Windows/*.cpp" "src/Paradox/Platform/Windows/*.h")
    list(APPEND PARADOX_SOURCES ${WIN_SOURCES})
endif()

if (CMAKE_HOST_UNIX)
    message(STATUS "Paradox: Using Linux")
    file(GLOB_RECURSE LINUX_SOURCES "src/Paradox/Platform/Linux/*.cpp" "src/Paradox/Platform/Linux/*.h")
    list(APPEND PARADOX_SOURCES ${LINUX_SOURCES})
endif()

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/src FILES ${PARADOX_SOURCES})

if (PX_BUILD_DLL)
    message(STATUS "Paradox: Building as shared library")
    add_library(Paradox SHARED ${PARADOX_SOURCES})
    if (MSVC)
        configure_file(
            ${CMAKE_CURRENT_SOURCE_DIR}/version.rc.in
            ${CMAKE_CURRENT_BINARY_DIR}/version.rc
            @ONLY)
        target_sources(Paradox PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/version.rc)
    endif()
else()
    message(STATUS "Paradox: Building as static library")
    add_library(Paradox STATIC ${PARADOX_SOURCES})
endif()

if (MSVC)
    set_target_properties(Paradox PROPERTIES VS_GLOBAL_DisableFastUpToDateCheck true)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
    target_link_options(Paradox PRIVATE $<$<CONFIG:Debug>:/NODEFAULTLIB:LIBCMT>)
endif()

target_include_directories(Paradox PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_include_directories(Paradox SYSTEM PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/vendor/glm/include
    ${CMAKE_CURRENT_SOURCE_DIR}/vendor/rapidjson/include
    ${CMAKE_CURRENT_SOURCE_DIR}/vendor/entt/include
)

target_compile_definitions(Paradox PUBLIC PX_VERSION="${PX_VERSION}")

if (PX_INCLUDE_SPDLOG)
    message(STATUS "Paradox: Using spdlog for logging")
    target_compile_definitions(Paradox PUBLIC PX_INCLUDE_SPDLOG)
    target_include_directories(Paradox PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/vendor/spdlog/include)
endif()

if (PX_INCLUDE_VULKAN)
    target_compile_definitions(Paradox PRIVATE PX_INCLUDE_VULKAN)
    find_package(Vulkan REQUIRED)
    target_link_libraries(Paradox PRIVATE Vulkan::Vulkan)
endif()

if (PX_INCLUDE_GLFW)
    target_compile_definitions(Paradox PRIVATE PX_INCLUDE_GLFW)
endif()

if (PX_INCLUDE_OPENGL)
    target_compile_definitions(Paradox PRIVATE PX_INCLUDE_OPENGL)
endif()

if (PX_INCLUDE_GLAD)
    message(STATUS "Paradox: Including GLAD")
    target_compile_definitions(Paradox PRIVATE PX_INCLUDE_GLAD)
endif()

if (PX_INCLUDE_IMGUI)
    target_compile_definitions(Paradox PUBLIC PX_INCLUDE_IMGUI)
endif()

if (PX_INCLUDE_TRACY)
    message(STATUS "Paradox: Including Tracy")
    target_compile_definitions(Paradox PUBLIC PX_INCLUDE_TRACY)
endif()

if (PX_INCLUDE_VITASDK)
    include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)
    target_compile_definitions(Paradox PRIVATE PX_INCLUDE_VITASDK)
    target_include_directories(Paradox PUBLIC
        $ENV{VITASDK}/arm-vita-eabi/include
        $ENV{VITASDK}/arm-vita-eabi/include/freetype2
    )
    target_link_libraries(Paradox PRIVATE
        freetype
        png
        z
        vitaGL
        vita2d
        SceLibKernel_stub
        ScePower_stub
        SceAppMgr_stub
        SceAppUtil_stub
        mathneon
        c
        SceCommonDialog_stub
        m
        SceGxm_stub
        SceDisplay_stub
        ScePgf_stub
        SceSysmodule_stub
        SceUsbSerial_stub
        SceUsbd_stub
        SceTouch_stub
        SceAudio_stub
        SceNet_stub
        zip
        bz2
        vitashark
        SceShaccCgExt
        taihen_stub
        SceShaccCg_stub
        SceKernelDmacMgr_stub
        SceCtrl_stub
        SceRtc_stub
        stdc++
        pthread
    )
endif()

target_precompile_headers(Paradox PRIVATE src/pxpch.h)

target_compile_definitions(Paradox PRIVATE
    $<$<CONFIG:Debug>:PX_DEBUG>
    $<$<CONFIG:Release>:PX_RELEASE>
    $<$<CONFIG:Dist>:PX_DIST>
    $<$<BOOL:${PX_BUILD_DLL}>:PX_DLL_EXPORT>
)

target_compile_definitions(Paradox PUBLIC
    $<$<BOOL:${PX_BUILD_DLL}>:PX_BUILD_DLL>
)

# Compiler options (GCC/Clang)
target_compile_options(Paradox PRIVATE
    $<$<CONFIG:Release>:-O2>
    $<$<CONFIG:Dist>:-O2>
)

if (MSVC)
    target_compile_options(Paradox PRIVATE /MP)
endif()

# Building from vendor
add_subdirectory(vendor/stb_image)
target_link_libraries(Paradox PRIVATE stb_image)

if (PX_INCLUDE_GLFW)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    set(GLFW_LIBRARY_TYPE "STATIC" CACHE STRING "" FORCE)
    add_subdirectory(vendor/glfw)
    target_link_libraries(Paradox PRIVATE glfw)
endif()

if (PX_INCLUDE_GLAD)
    add_subdirectory(vendor/glad)
    target_link_libraries(Paradox PRIVATE glad)
endif()

if (PX_INCLUDE_IMGUI)
    add_subdirectory(vendor/imgui)
    target_link_libraries(Paradox PUBLIC imgui)
endif()

if (PX_INCLUDE_TRACY)
    if (PX_BUILD_DLL)
        set(TRACY_STATIC OFF CACHE BOOL "" FORCE)
    else()
        set(TRACY_STATIC ON CACHE BOOL "" FORCE)
    endif()
    set(TRACY_ENABLE ON CACHE BOOL "" FORCE)
    set(TRACY_ON_DEMAND ON CACHE BOOL "" FORCE)
    add_subdirectory(vendor/tracy)
    target_link_libraries(Paradox PUBLIC TracyClient)
endif()

set(PX_EXPORT_TARGETS Paradox)
foreach(t imgui TracyClient glfw glad stb_image)
    if (TARGET ${t})
        list(APPEND PX_EXPORT_TARGETS ${t})
    endif()
endforeach()

# When hot reloading for the editor, this needs to be in the source folder
# However when packaging the runtime, it overrides it so this switch fixes the issue.
if (PX_INCLUDE_EDITOR)
    set(PX_EXPORT_FILE_PATH "${CMAKE_SOURCE_DIR}/ParadoxTargets.cmake")
else()
    set(PX_EXPORT_FILE_PATH "${CMAKE_BINARY_DIR}/ParadoxTargets.cmake")
endif()
export(TARGETS ${PX_EXPORT_TARGETS} FILE "${PX_EXPORT_FILE_PATH}")