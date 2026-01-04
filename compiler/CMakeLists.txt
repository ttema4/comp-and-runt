file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "src/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "src/main.cpp")

add_library(compiler_core STATIC ${SOURCES})
target_include_directories(compiler_core PUBLIC include)

add_executable(compiler src/main.cpp)
target_link_libraries(compiler PRIVATE compiler_core)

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
        GTest::gtest_main
)

gtest_discover_tests(compiler_tests)