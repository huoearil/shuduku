@echo off
chcp 65001 >nul
setlocal

where g++ >nul 2>nul
if %errorlevel%==0 (
    echo 使用 g++ 编译...
    g++ -std=c++17 -O2 -Wall -finput-charset=UTF-8 -fexec-charset=UTF-8 -o sudoku.exe src\main.cpp src\Sudoku.cpp src\Game.cpp
    if %errorlevel%==0 (
        echo 编译成功: sudoku.exe
        exit /b 0
    )
    echo g++ 编译失败，尝试 CMake...
)

where cmake >nul 2>nul
if %errorlevel%==0 (
    echo 使用 CMake 编译...
    if not exist build mkdir build
    cmake -S . -B build
    cmake --build build --config Release
    exit /b %errorlevel%
)

echo 未找到 g++ 或 cmake，请先安装 MinGW 或 Visual Studio。
exit /b 1
