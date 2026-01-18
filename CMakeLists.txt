# reference from Assignment 0
cmake_minimum_required(VERSION 3.6)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# set the project name
project(Archipelago)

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