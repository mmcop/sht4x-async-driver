cmake_minimum_required(VERSION 3.22)

project(sht4x_async_driver
        VERSION 1.0.0
        DESCRIPTION "Non-blocking driver for Sensirion SHT4x"
        LANGUAGES CXX
)

# Library target. No toolchain, CPU flags or HAL here:
# the project that includes this file decides how it is compiled.
add_library(sht4x STATIC
            src/sht4x.cpp
)
add_library(sht4x::sht4x ALIAS sht4x)

target_include_directories(sht4x PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(sht4x PUBLIC cxx_std_17)

target_compile_options(sht4x PRIVATE
        -Wall -Wextra -Wpedantic
)

# Host unit tests, only when this repo is opened directly
if(PROJECT_IS_TOP_LEVEL)
    option(SHT4X_BUILD_TESTS "Build host unit tests" OFF)
    if(SHT4X_BUILD_TESTS)
        add_subdirectory(tests)
    endif()
endif()
