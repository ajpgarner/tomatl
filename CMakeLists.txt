# CMAKE requirements and settings
cmake_minimum_required(VERSION 4.5)

# Project info
project(TOMATL LANGUAGES C CXX)
include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 26)

# First-party code is built as strict ISO C++ (no compiler extensions)
set(CMAKE_CXX_EXTENSIONS OFF)

# Library definition
add_library(tomatl STATIC)

# Interface
target_sources(tomatl
        PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/src
        FILES
        src/date_parser.cppm
        src/errors.cppm
        src/number_parser.cppm
        src/tomatl.cppm
        src/parser.cppm
        src/unicode.cppm
        src/values.cppm
)

# Implementation
target_sources(tomatl
        PRIVATE
        src/any_vector.cpp
        src/date_parser.cpp
        src/number_parser.cpp
        src/table.cpp
        src/table_array.cpp
        src/parser.cpp
)

# Make sure modules are located
set_target_properties(tomatl PROPERTIES CXX_SCAN_FOR_MODULES ON)

# TOMATL Unit tests
add_subdirectory(tests)
