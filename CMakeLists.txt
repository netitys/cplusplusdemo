cmake_minimum_required(VERSION 3.20)
project(AwsSesEmail LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.15.3
)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.13.0.zip
)

FetchContent_MakeAvailable(httplib googletest)

include(GoogleTest)

find_package(OpenSSL REQUIRED)

set(SRC_FILES
    src/aws_signer.cpp
    src/aws_ses_request_builder.cpp
    src/aws_ses_client.cpp
    src/httplib_http_client.cpp
)

add_library(aws_ses STATIC ${SRC_FILES})

target_include_directories(aws_ses
    PUBLIC
        src
)

target_link_libraries(aws_ses
    PUBLIC
        OpenSSL::SSL
        OpenSSL::Crypto
        httplib::httplib
)

target_compile_definitions(aws_ses
    PUBLIC
        CPPHTTPLIB_OPENSSL_SUPPORT
)

add_executable(send_email src/main.cpp)
target_link_libraries(send_email PRIVATE aws_ses)

enable_testing()

add_executable(unit_tests
    tests/unit/aws_signer_test.cpp
)

target_link_libraries(unit_tests PRIVATE aws_ses GTest::gtest_main)

gtest_discover_tests(unit_tests)

add_executable(integration_tests
    tests/integration/aws_ses_client_integration_test.cpp
)

target_link_libraries(integration_tests PRIVATE aws_ses GTest::gtest_main)

gtest_discover_tests(integration_tests)
