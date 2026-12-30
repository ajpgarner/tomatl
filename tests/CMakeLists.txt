# Include gtest, unless a parent project already provides it
if(NOT TARGET GTest::gtest_main)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/gtest/CMakeLists.txt")
        message(STATUS "tomatl: GTest not available, skipping test build.")
        return()
    endif()
    add_subdirectory(gtest)
endif()


# Unit tests
add_executable(tomatl_tests
    src/test_date_parser.cpp
    src/test_number_parser.cpp
    src/test_parser.cpp
    src/test_unicode.cpp
    src/test_values.cpp
    src/utils/datetime_test_utils.cpp
)

# Link libraries for unit tests
target_link_libraries(tomatl_tests PRIVATE
    tomatl
    GTest::gtest_main
)

# Tests must also be considered for module resolution
set_target_properties(tomatl_tests PROPERTIES CXX_SCAN_FOR_MODULES ON)
