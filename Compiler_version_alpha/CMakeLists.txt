cmake_minimum_required(VERSION 4.1)
project(comp_and_runt)

set(CMAKE_CXX_STANDARD 14)

include_directories(include)
include_directories(include/tokenizer)
include_directories(src/tokenizer)

add_executable(comp_and_runt
        include/tokenizer/Token.hpp
        src/tokenizer/Tokenizer.cpp
        include/tokenizer/Tokenizer.hpp
        main.cpp)
