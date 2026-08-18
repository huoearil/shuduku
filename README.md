# shuduku

**初始版本 `shuduku`** — 纯 C++ 控制台数独小游戏。

随机生成唯一解谜题，支持四种难度、笔记、提示、撤销和错误高亮。

| 项 | 值 |
| --- | --- |
| 版本名 | `shuduku` |
| 版本号 | 0.1.0 |
| 定位 | 首个可玩发布版 |

## 编译

Windows（已安装 MinGW 的 `g++`）：

```bat
build.bat
```

或手动：

```bat
g++ -std=c++17 -O2 -o sudoku.exe src\main.cpp src\Sudoku.cpp src\Game.cpp
```

CMake：

```bat
cmake -S . -B build
cmake --build build --config Release
```

## 运行

```bat
sudoku.exe
```

建议在 Windows Terminal 中运行，以保证 UTF-8 框线和颜色正常显示。

## 操作

| 按键 | 作用 |
| --- | --- |
| 方向键 / WASD | 移动光标 |
| 1-9 | 填入数字 |
| 0 / X / Del | 清除当前格 |
| Tab | 笔记模式（候选数字） |
| H | 提示当前格 |
| U / Z | 撤销 |
| R | 重开本题 |
| N | 新开一局（同难度） |
| Esc / Q | 返回菜单 |
