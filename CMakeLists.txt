cmake_minimum_required(VERSION 3.10)
project(sudoku LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(sudoku
    src/main.cpp
    src/Sudoku.cpp
    src/Game.cpp
)

target_include_directories(sudoku PRIVATE src)

if(MSVC)
    target_compile_options(sudoku PRIVATE /utf-8 /W4)
else()
    target_compile_options(sudoku PRIVATE -Wall -Wextra -Wpedantic -finput-charset=UTF-8)
endif()
