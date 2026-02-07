file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "src/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "src/main.cpp")

add_library(vm_core STATIC ${SOURCES})
target_include_directories(vm_core PUBLIC include)
target_link_libraries(vm_core PRIVATE project_options)

add_executable(vm src/main.cpp)
target_link_libraries(vm PRIVATE vm_core project_options)
set_target_properties(vm PROPERTIES 
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_NAME "vm-hooda"
)

add_executable(vm_tests 
    tests/basic_test.cpp
    tests/gc_test.cpp
    tests/jit_test.cpp
    tests/helpers/TestHelpers.cpp
)
target_link_libraries(vm_tests PRIVATE vm_core project_options GTest::gtest_main)
gtest_discover_tests(vm_tests)