# reference from Assignment 0
cmake_minimum_required(VERSION 3.6)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# set the project name
project(Archipelago LANGUAGES CXX)

include(FetchContent)

FetchContent_Declare(
  entt
  GIT_REPOSITORY https://github.com/skypjack/entt.git
  GIT_TAG        v3.16.0 # Use a specific version tag for stability
)

FetchContent_MakeAvailable(entt)

set(ENTT_INSTALL ON CACHE BOOL "Install EnTT alongside project")

# generate the folder path location in a header file
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/ext/project_path.hpp.in" "${CMAKE_CURRENT_SOURCE_DIR}/ext/project_path.hpp")

# add the executable
add_executable(
    Archipelago
    src/main.cpp
)

# fix visual studio startup project and structure
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT Archipelago)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
add_compile_options(-Wfatal-errors)

target_link_libraries(Archipelago PRIVATE EnTT::EnTT)