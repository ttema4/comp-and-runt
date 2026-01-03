cmake_minimum_required(VERSION 3.10)
project(comp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Include directories
include_directories(include)

# Find source files (excluding main.cpp for tests)
file(GLOB_RECURSE ALL_SOURCES "src/*.cpp")
set(COMPILER_LOGIC ${ALL_SOURCES})
list(FILTER COMPILER_LOGIC EXCLUDE REGEX "src/main.cpp")

# --- Main Executable ---
add_executable(compiler src/main.cpp ${COMPILER_LOGIC})

# --- Testing ---
enable_testing()
find_package(GTest REQUIRED)

add_executable(compiler_tests
        tests/tokenizer_test.cpp
        tests/parser_test.cpp
        tests/semantic_test.cpp
        tests/generator_test.cpp
        tests/integration_test.cpp
        ${COMPILER_LOGIC}
)

target_link_libraries(compiler_tests
        GTest::gtest
        GTest::gtest_main
)

target_include_directories(compiler_tests PRIVATE include)

add_test(NAME AllCompilerTests COMMAND compiler_tests)