cmake_minimum_required(VERSION 3.16)

include_directories(include)
set(SOURCES
    src/hk/hook/detail/WriteRoUtil.cpp
    src/hk/services/chicken/ro.cpp
    )
add_library(Chicken ${SOURCES})

include(../../../config/config.cmake)
include(../../cmake/apply_config.cmake)

apply_config(Chicken)

target_include_directories(Chicken PRIVATE include src ${CMAKE_CURRENT_BINARY_DIR})

set(ROOTDIR ${CMAKE_CURRENT_SOURCE_DIR}/../../)
