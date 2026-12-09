cmake_minimum_required(VERSION 3.16)

include_directories(include)
set(SOURCES
    src/hk/sm/detail/steal.cpp
    )
add_library(StealSM ${SOURCES})

include(../../../config/config.cmake)
include(../../cmake/apply_config.cmake)

apply_config(StealSM)

target_include_directories(StealSM PRIVATE include src ${CMAKE_CURRENT_BINARY_DIR})

set(ROOTDIR ${CMAKE_CURRENT_SOURCE_DIR}/../../)
