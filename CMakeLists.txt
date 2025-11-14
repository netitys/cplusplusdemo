cmake_minimum_required(VERSION 3.14)
project(MyCppProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Main library or executable (adjust as needed)
file(GLOB SRC_FILES src/*.cpp)
add_library(mainlib ${SRC_FILES})

# Fetch GoogleTest
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/heads/main.zip
)
FetchContent_MakeAvailable(googletest)

# Tests
enable_testing()
file(GLOB TEST_FILES tests/*.cpp)
add_executable(tests ${TEST_FILES})
target_link_libraries(tests PRIVATE mainlib gtest_main)
add_test(NAME tests COMMAND tests)
