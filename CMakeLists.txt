# reference from Assignment 0
cmake_minimum_required(VERSION 3.6)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# set the project name
project(Archipelago LANGUAGES C CXX)

# Build cache launcher (ccache/sccache)
option(ENABLE_COMPILER_CACHE "Use a compiler cache launcher when available (ccache/sccache)" ON)
option(ENABLE_UNITY_BUILD "Enable Unity (Jumbo) builds" OFF)
set(COMPILER_CACHE_PROGRAM "")

if (ENABLE_COMPILER_CACHE)
    find_program(CCACHE_PROGRAM NAMES ccache)
    find_program(SCCACHE_PROGRAM NAMES sccache)

    if (CCACHE_PROGRAM)
        set(COMPILER_CACHE_PROGRAM "${CCACHE_PROGRAM}")
    elseif (SCCACHE_PROGRAM)
        set(COMPILER_CACHE_PROGRAM "${SCCACHE_PROGRAM}")
    endif ()

    if (COMPILER_CACHE_PROGRAM)
        message(STATUS "Using compiler cache launcher: ${COMPILER_CACHE_PROGRAM}")
        set(CMAKE_C_COMPILER_LAUNCHER "${COMPILER_CACHE_PROGRAM}")
        set(CMAKE_CXX_COMPILER_LAUNCHER "${COMPILER_CACHE_PROGRAM}")
    else ()
        message(STATUS "ENABLE_COMPILER_CACHE=ON but no ccache/sccache executable was found")
    endif ()
endif ()

# Prioritize fast linkers: mold > lld > default
find_program(MOLD_EXE NAMES mold)
find_program(LLD_EXE NAMES lld)

if (MOLD_EXE)
    message(STATUS "Using mold linker: ${MOLD_EXE}")
    add_link_options("-fuse-ld=mold")
elseif (LLD_EXE)
    message(STATUS "Using lld linker: ${LLD_EXE}")
    add_link_options("-fuse-ld=lld")
endif ()

# generate the folder path location in a header file
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/ext/project_path.hpp.in" "${CMAKE_CURRENT_SOURCE_DIR}/ext/project_path.hpp")

# nice hierarchichal structure in MSVC
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# detect OS
if (${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
    set(IS_OS_MAC 1)
elseif (${CMAKE_SYSTEM_NAME} MATCHES "Linux")
    set(IS_OS_LINUX 1)
elseif (${CMAKE_SYSTEM_NAME} MATCHES "Windows")
    set(IS_OS_WINDOWS 1)
else ()
    message(FATAL_ERROR "OS ${CMAKE_SYSTEM_NAME} was not recognized")
endif ()

# You can switch to use the file GLOB for simplicity but at your own risk
file(GLOB_RECURSE SOURCE_FILES src/*.cpp src/*.hpp)
file(GLOB_RECURSE EXTERNAL_FILES ext/*.cpp ext/*.hpp ext/*.c)

# external libraries will be installed into /usr/local/include and /usr/local/lib but that folder is not automatically included in the search on MACs
if (IS_OS_MAC)
    include_directories(/usr/local/include)
    link_directories(/usr/local/lib)

    # 2024-09-24 - added for M-series Mac's
    include_directories(/opt/homebrew/include)
    link_directories(/opt/homebrew/lib)
endif ()

# add the executable
add_executable(${PROJECT_NAME} ${SOURCE_FILES} ${EXTERNAL_FILES} "src/systems/puzzle/maze_system.cpp")

# Ensure release-class builds are fully optimized across toolchains.
if (MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
            $<$<OR:$<CONFIG:Release>,$<CONFIG:RelWithDebInfo>>:/O2>
    )
else ()
    target_compile_options(${PROJECT_NAME} PRIVATE
            $<$<OR:$<CONFIG:Release>,$<CONFIG:RelWithDebInfo>>:-O3>
    )
endif ()

# Disable console window on Windows for Release builds
if (IS_OS_WINDOWS AND CMAKE_BUILD_TYPE STREQUAL "Release")
    set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE ON)
    if (MSVC)
        target_link_options(${PROJECT_NAME} PRIVATE "/ENTRY:mainCRTStartup")
    elseif (MINGW)
        target_link_options(${PROJECT_NAME} PRIVATE "-mwindows")
    endif ()
endif ()

if (ENABLE_UNITY_BUILD)
    set_target_properties(${PROJECT_NAME} PROPERTIES UNITY_BUILD ON)
    set_source_files_properties(${EXTERNAL_FILES} PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)
endif ()
target_include_directories(${PROJECT_NAME} PUBLIC src/)
target_compile_definitions(${PROJECT_NAME} PRIVATE
        GLM_ENABLE_EXPERIMENTAL
        $<$<CONFIG:Debug>:ARCHI_DEBUG=1>
        $<$<NOT:$<CONFIG:Debug>>:ARCHI_DEBUG=0>
)

# clang-tidy (portable)
option(ENABLE_CLANG_TIDY "Run clang-tidy during build" OFF)

if (ENABLE_CLANG_TIDY)
    find_program(CLANG_TIDY_EXE NAMES clang-tidy clang-tidy-17 clang-tidy-16)

    if (CLANG_TIDY_EXE)
        set(CLANG_TIDY_COMMAND "${CLANG_TIDY_EXE}" "--extra-arg=-std=c++17")

        set_target_properties(${PROJECT_NAME} PROPERTIES CXX_CLANG_TIDY "${CLANG_TIDY_COMMAND}")
    else ()
        message(WARNING "clang-tidy requested but not found. Disable with -DENABLE_CLANG_TIDY=OFF")
    endif ()
endif ()

option(ENABLE_WERROR "Treat warnings as errors" ON)

# Added this so policy CMP0065 doesn't scream
set_target_properties(${PROJECT_NAME} PROPERTIES ENABLE_EXPORTS 0)

# External header-only libraries in the ext/
target_include_directories(${PROJECT_NAME} PUBLIC ext/)
target_include_directories(${PROJECT_NAME} PUBLIC ext/stb_image/)

# Glad
target_include_directories(${PROJECT_NAME} PUBLIC ext/glad/include)
target_sources(${PROJECT_NAME} PRIVATE ext/glad/src/glad.c)

# ImGui
target_include_directories(${PROJECT_NAME} PUBLIC ext/imgui/)
target_sources(${PROJECT_NAME} PRIVATE
        ext/imgui/imgui.cpp
        ext/imgui/imgui_demo.cpp
        ext/imgui/imgui_draw.cpp
        ext/imgui/imgui_tables.cpp
        ext/imgui/imgui_widgets.cpp
        ext/imgui/imgui_impl_glfw.cpp
        ext/imgui/imgui_impl_opengl3.cpp
)

# FreeType
target_include_directories(${PROJECT_NAME} PUBLIC ext/freetype/include)

# Find OpenGL
find_package(OpenGL REQUIRED)

if (OPENGL_FOUND)
    target_include_directories(${PROJECT_NAME} PUBLIC ${OPENGL_INCLUDE_DIR})
    target_link_libraries(${PROJECT_NAME} PUBLIC ${OPENGL_gl_LIBRARY})
endif ()

include(FetchContent)

FetchContent_Declare(
        glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG 1.0.3
)

FetchContent_MakeAvailable(glm)

# glfw, sdl could be precompiled (on windows) or installed by a package manager (on OSX and Linux)
if (IS_OS_LINUX OR IS_OS_MAC)
    # Try to find packages rather than to use the precompiled ones
    # Since we're on OSX or Linux, we can just use pkgconfig.
    find_package(PkgConfig REQUIRED)

    pkg_search_module(GLFW REQUIRED glfw3)

    pkg_search_module(SDL2 REQUIRED sdl2)
    pkg_search_module(SDL2MIXER REQUIRED SDL2_mixer)
    pkg_search_module(FREETYPE REQUIRED freetype2)

    # Link Frameworks on OSX
    if (IS_OS_MAC)
        find_library(COCOA_LIBRARY Cocoa)
        find_library(CF_LIBRARY CoreFoundation)
        target_link_libraries(${PROJECT_NAME} PUBLIC ${COCOA_LIBRARY} ${CF_LIBRARY})
    endif ()

    # Increase warning level
    set_source_files_properties(${SOURCE_FILES} PROPERTIES
            COMPILE_OPTIONS "-Wall;-Wextra"
    )

    if (ENABLE_WERROR AND CMAKE_BUILD_TYPE STREQUAL "Debug")
        set_property(SOURCE ${SOURCE_FILES} APPEND PROPERTY COMPILE_OPTIONS "-Werror")
    endif ()
elseif (IS_OS_WINDOWS)
    # https://stackoverflow.com/questions/17126860/cmake-link-precompiled-library-depending-on-os-and-architecture
    set(GLFW_FOUND TRUE)
    set(SDL2_FOUND TRUE)
    set(FREETYPE_FOUND TRUE)

    # include directories
    set(GLFW_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/ext/glfw/include")
    set(SDL2_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/ext/sdl/include/SDL")
    set(FREETYPE_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/ext/freetype/include")

    # library files
    set(GLFW_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/ext/glfw/lib/glfw3dll-x64.lib")
    set(SDL2_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/ext/sdl/lib/SDL2-2.32.10.lib")
    set(SDL2MIXER_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/ext/sdl/lib/SDL2_mixer-2.8.1.lib")
    set(FREETYPE_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/ext/freetype/lib/freetype.lib")

    # matching DLLs
    set(GLFW_DLL "${CMAKE_CURRENT_SOURCE_DIR}/ext/glfw/lib/glfw3-x64.dll")
    set(SDL_DLL "${CMAKE_CURRENT_SOURCE_DIR}/ext/sdl/lib/SDL2-2.32.10.dll")
    set(SDLMIXER_DLL "${CMAKE_CURRENT_SOURCE_DIR}/ext/sdl/lib/SDL2_mixer-2.8.1.dll")
    set(FREETYPE_DLL "${CMAKE_CURRENT_SOURCE_DIR}/ext/freetype/lib/freetype.dll")

    # copy DLLs to build folder and remove if necessary name
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${GLFW_DLL}"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/glfw3.dll")

    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDL_DLL}"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/SDL2.dll")

    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SDLMIXER_DLL}"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/SDL2_mixer.dll")

    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${FREETYPE_DLL}"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/freetype.dll")

    if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        # Copy MinGW runtime DLLs beside the exe to avoid missing libs errors.
        get_filename_component(MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
        set(MINGW_RUNTIME_DLLS
                "libstdc++-6.dll"
                "libwinpthread-1.dll"
                "libpthread-1.dll"
                "libgcc_s_seh-1.dll"
                "libgcc_s_dw2-1.dll"
        )

        foreach (MINGW_RUNTIME_DLL IN LISTS MINGW_RUNTIME_DLLS)
            set(MINGW_RUNTIME_DLL_PATH "${MINGW_BIN_DIR}/${MINGW_RUNTIME_DLL}")

            if (EXISTS "${MINGW_RUNTIME_DLL_PATH}")
                add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${MINGW_RUNTIME_DLL_PATH}"
                        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/${MINGW_RUNTIME_DLL}")
            endif ()
        endforeach ()
    endif ()

    # increase warning level from default 3 to 4
    add_compile_options(/w4)

    if (ENABLE_WERROR AND CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_options(/wx)

        # turn warning "not all control paths return a value" into an error
        add_compile_options(/we4715)
    endif ()

    # use sane exception handling, rather than trying to catch segfaults and allowing resource
    # leaks and UB. Yup... See "Default exception handling behavior" at
    # https://docs.microsoft.com/en-us/cpp/build/reference/eh-exception-handling-model?view=vs-2019
    add_compile_options(/EHsc)

    if (ENABLE_WERROR AND CMAKE_BUILD_TYPE STREQUAL "Debug")
        # turn warning C4239 (non-standard extension that allows temporaries to be bound to
        # non-const references, yay microsoft) into an error
        add_compile_options(/we4239)
    endif ()
endif ()

# if we can't find the include and lib, then report error and quit.
if (NOT GLFW_FOUND OR NOT SDL2_FOUND OR NOT FREETYPE_FOUND)
    if (NOT GLFW_FOUND)
        message(FATAL_ERROR "Can't find GLFW.")
    elseif (NOT SDL2_FOUND)
        message(FATAL_ERROR "Can't find SDL.")
    else ()
        message(FATAL_ERROR "Can't find FREETYPE.")
    endif ()
endif ()

target_include_directories(${PROJECT_NAME} PUBLIC ${GLFW_INCLUDE_DIRS})
target_include_directories(${PROJECT_NAME} PUBLIC ${SDL2_INCLUDE_DIRS} ${SDL2MIXER_INCLUDE_DIRS})

target_link_libraries(${PROJECT_NAME} PUBLIC ${GLFW_LIBRARIES} ${SDL2_LIBRARIES} ${SDL2MIXER_LIBRARIES} ${FREETYPE_LIBRARIES} glm::glm)

# needed to add this for Linux
if (IS_OS_LINUX)
    target_link_libraries(${PROJECT_NAME} PUBLIC glfw ${CMAKE_DL_LIBS})
endif ()

# fix visual studio startup project and structure
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT Archipelago)

FetchContent_Declare(
        json
        URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
)

FetchContent_MakeAvailable(json)

target_link_libraries(Archipelago PRIVATE glm::glm nlohmann_json::nlohmann_json)

option(ENABLE_PCH "Enable precompiled headers for C++ sources" ON)

if (ENABLE_PCH)
    if (ENABLE_CLANG_TIDY)
        message(STATUS "ENABLE_CLANG_TIDY=ON: skipping PCH to avoid clang-diagnostic-ignored-gch")

        # WE MUST ADD THIS so the files still know what vector/glm are!
        if (MSVC)
            target_compile_options(Archipelago PRIVATE "/FI${CMAKE_CURRENT_SOURCE_DIR}/src/core/pch.hpp")
        else()
            target_compile_options(Archipelago PRIVATE "-include${CMAKE_CURRENT_SOURCE_DIR}/src/core/pch.hpp")
        endif()

    else ()
        target_precompile_headers(Archipelago PRIVATE
                "$<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_SOURCE_DIR}/src/core/pch.hpp>"
        )
    endif ()
endif ()

if (CMAKE_BUILD_TYPE STREQUAL "Debug" AND EXTRA_DEBUG_INFO MATCHES "ON")
    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        set_property(SOURCE ${SOURCE_FILES} APPEND PROPERTY
                COMPILE_OPTIONS "-Wshadow;-Wno-error=shadow;-Wformat-security;-Wfatal-errors;-g;-fsanitize=address,undefined;-fno-omit-frame-pointer;-D_GLIBCXX_DEBUG;-DDEBUG"
        )
        target_link_options(${PROJECT_NAME} PRIVATE -fsanitize=address,undefined)
    elseif (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        set_property(SOURCE ${SOURCE_FILES} APPEND PROPERTY

                # COMPILE_OPTIONS "/fsanitize=address /Zi /D_DEBUG /DDEBUG"
                COMPILE_OPTIONS "/fsanitize=address;/Zi;/D_DEBUG;/DDEBUG"
        )
        target_link_options(${PROJECT_NAME} PRIVATE /fsanitize=address)
    else ()
        message(FATAL_ERROR "Using an unknown or unsupported compiler type")
    endif ()
endif ()

# --- INSTALL & PACKAGING ---

# Install the executable
install(TARGETS ${PROJECT_NAME} DESTINATION .)

# Install asset directories
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets" DESTINATION .)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/configs" DESTINATION .)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/shaders" DESTINATION .)

if (IS_OS_WINDOWS)
    install(FILES "${GLFW_DLL}" DESTINATION . RENAME "glfw3.dll")
    install(FILES "${SDL_DLL}" DESTINATION . RENAME "SDL2.dll")
    install(FILES "${SDLMIXER_DLL}" DESTINATION . RENAME "SDL2_mixer.dll")
    install(FILES "${FREETYPE_DLL}" DESTINATION . RENAME "freetype.dll")
    
    if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        foreach (MINGW_RUNTIME_DLL IN LISTS MINGW_RUNTIME_DLLS)
            set(MINGW_RUNTIME_DLL_PATH "${MINGW_BIN_DIR}/${MINGW_RUNTIME_DLL}")
            if (EXISTS "${MINGW_RUNTIME_DLL_PATH}")
                install(FILES "${MINGW_RUNTIME_DLL_PATH}" DESTINATION .)
            endif()
        endforeach()
    endif()
endif()

# CPack configuration
set(CPACK_GENERATOR "ZIP")
set(CPACK_PACKAGE_NAME "${PROJECT_NAME}")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_FILE_NAME "${PROJECT_NAME}-${CMAKE_SYSTEM_NAME}")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)

include(CPack)
