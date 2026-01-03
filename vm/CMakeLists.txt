cmake_minimum_required(VERSION 3.12)
project(VM VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "src/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "src/main.cpp")

add_library(vm_core STATIC ${SOURCES})
target_include_directories(vm_core PUBLIC include)

if(MSVC)
    target_compile_options(vm_core PRIVATE /W4)
else()
    target_compile_options(vm_core PRIVATE -Wall -Wextra -pedantic)
endif()

add_executable(vm src/main.cpp)
target_link_libraries(vm PRIVATE vm_core)

function(create_vm_test test_name source_file)
    add_executable(${test_name} ${source_file})
    target_link_libraries(${test_name} PRIVATE vm_core)
    add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

create_vm_test(BasicTests tests/basic_test.cpp)
create_vm_test(GCTests    tests/gc_test.cpp)
create_vm_test(JitTests   tests/jit_test.cpp)