cmake_minimum_required(VERSION 3.10)
project(VM VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Include directories
include_directories(include)

# Find source files (excluding main.cpp for tests)
file(GLOB_RECURSE SOURCES "src/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "src/main.cpp")

# --- Main Executable ---
add_executable(vm src/main.cpp ${SOURCES})

# --- Tests ---
add_executable(vm_basic_tests tests/basic_test.cpp ${SOURCES})
add_executable(vm_gc_tests tests/gc_test.cpp ${SOURCES})
add_executable(vm_jit_tests tests/jit_test.cpp ${SOURCES})

# Compiler warnings
if(MSVC)
    target_compile_options(vm PRIVATE /W4)
    target_compile_options(vm_basic_tests PRIVATE /W4)
    target_compile_options(vm_gc_tests PRIVATE /W4)
    target_compile_options(vm_jit_tests PRIVATE /W4)
else()
    target_compile_options(vm PRIVATE -Wall -Wextra -pedantic)
    target_compile_options(vm_basic_tests PRIVATE -Wall -Wextra -pedantic)
    target_compile_options(vm_gc_tests PRIVATE -Wall -Wextra -pedantic)
    target_compile_options(vm_jit_tests PRIVATE -Wall -Wextra -pedantic)
endif()
