file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "src/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "src/main.cpp")

add_library(compiler_core STATIC ${SOURCES})
target_include_directories(compiler_core PUBLIC include)
target_link_libraries(compiler_core PRIVATE project_options)

add_executable(compiler src/main.cpp)
target_link_libraries(compiler PRIVATE compiler_core project_options)
set_target_properties(compiler PROPERTIES 
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_NAME "runt-compiler"
)

add_executable(compiler_tests
        tests/tokenizer_test.cpp
        tests/parser_test.cpp
        tests/semantic_test.cpp
        tests/generator_test.cpp
        tests/integration_test.cpp
)

target_link_libraries(compiler_tests
        PRIVATE
        compiler_core
        project_options
        GTest::gtest_main
)

gtest_discover_tests(compiler_tests)