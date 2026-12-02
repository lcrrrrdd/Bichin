cmake_minimum_required(VERSION 3.16)

# Project configuration
set(PROJECT_NAME "desktop_pet_robot")
set(PROJECT_VER "0.1.0")

# Include ESP-IDF build system
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(${PROJECT_NAME} VERSION ${PROJECT_VER})

# Component directories
set(EXTRA_COMPONENT_DIRS
    ${CMAKE_CURRENT_LIST_DIR}/components
    ${CMAKE_CURRENT_LIST_DIR}/main
)

# C standard
idf_build_set_property(COMPILE_OPTIONS "-std=gnu11" APPEND)
idf_build_set_property(COMPILE_OPTIONS "-std=gnu++17" APPEND)

# Warnings
idf_build_set_property(COMPILE_OPTIONS
    "-Wall"
    "-Wextra"
    "-Wpedantic"
    "-Wno-unused-parameter"
    "-Wno-unused-variable"
    APPEND
)

# Optimization
idf_build_set_property(COMPILE_OPTIONS "-O2" APPEND)

# Include directories
include_directories(${CMAKE_CURRENT_LIST_DIR}/main)