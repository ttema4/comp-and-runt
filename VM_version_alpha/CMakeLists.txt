cmake_minimum_required(VERSION 3.10)
project(VM VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Include directories
include_directories(include)

# Find all source files
file(GLOB_RECURSE SOURCES "src/*.cpp")

# Create executable
add_executable(vm ${SOURCES})

# Compiler warnings
if(MSVC)
    target_compile_options(vm PRIVATE /W4)
else()
    target_compile_options(vm PRIVATE -Wall -Wextra -pedantic)
endif()