cmake_minimum_required(VERSION 3.20)
project(DeLang)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(delang
        src/main.cpp
        src/lexer.cpp
        src/parser.cpp
        src/lexer.hpp
        src/parser.hpp
)