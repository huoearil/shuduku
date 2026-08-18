#pragma once

#include <iostream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <conio.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#ifndef ENABLE_QUICK_EDIT_MODE
#define ENABLE_QUICK_EDIT_MODE 0x0040
#endif
#ifndef ENABLE_EXTENDED_FLAGS
#define ENABLE_EXTENDED_FLAGS 0x0080
#endif
#else
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>
#endif

namespace term {

inline constexpr const char* reset = "\x1b[0m";
inline constexpr const char* bold = "\x1b[1m";
inline constexpr const char* dim = "\x1b[2m";
inline constexpr const char* reverse = "\x1b[7m";

inline constexpr const char* black = "\x1b[30m";
inline constexpr const char* red = "\x1b[31m";
inline constexpr const char* green = "\x1b[32m";
inline constexpr const char* yellow = "\x1b[33m";
inline constexpr const char* blue = "\x1b[34m";
inline constexpr const char* magenta = "\x1b[35m";
inline constexpr const char* cyan = "\x1b[36m";
inline constexpr const char* white = "\x1b[37m";

inline constexpr const char* brightBlack = "\x1b[90m";
inline constexpr const char* brightRed = "\x1b[91m";
inline constexpr const char* brightGreen = "\x1b[92m";
inline constexpr const char* brightYellow = "\x1b[93m";
inline constexpr const char* brightBlue = "\x1b[94m";
inline constexpr const char* brightMagenta = "\x1b[95m";
inline constexpr const char* brightCyan = "\x1b[96m";
inline constexpr const char* brightWhite = "\x1b[97m";

inline constexpr const char* bgYellow = "\x1b[43m";
inline constexpr const char* bgBrightYellow = "\x1b[103m";
inline constexpr const char* bgCyan = "\x1b[46m";
inline constexpr const char* bgBlue = "\x1b[44m";
inline constexpr const char* bgBrightBlack = "\x1b[100m";
inline constexpr const char* bgWhite = "\x1b[47m";

enum Key : int {
    Up = 1000,
    Down,
    Left,
    Right,
    Escape,
    Enter,
    Backspace,
    Delete,
    Tab,
    Home,
    End,
    CtrlC = 3
};

#ifdef _WIN32
inline DWORD originalOutMode = 0;
inline DWORD originalInMode = 0;
inline bool modeSaved = false;
#else
inline termios originalTermios{};
inline bool modeSaved = false;
#endif

inline void init() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    SetConsoleTitleW(L"shuduku - 数独");

    HANDLE hout = GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE hin = GetStdHandle(STD_INPUT_HANDLE);
    DWORD outMode = 0;
    DWORD inMode = 0;
    if (GetConsoleMode(hout, &outMode)) {
        originalOutMode = outMode;
        outMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING | ENABLE_PROCESSED_OUTPUT;
        SetConsoleMode(hout, outMode);
    }
    if (GetConsoleMode(hin, &inMode)) {
        originalInMode = inMode;
        inMode &= ~ENABLE_QUICK_EDIT_MODE;
        inMode |= ENABLE_EXTENDED_FLAGS;
        SetConsoleMode(hin, inMode);
    }
    modeSaved = true;
    CONSOLE_CURSOR_INFO cursor{1, FALSE};
    SetConsoleCursorInfo(hout, &cursor);
#else
    if (tcgetattr(STDIN_FILENO, &originalTermios) == 0) {
        modeSaved = true;
        termios raw = originalTermios;
        raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
        raw.c_cc[VMIN] = 1;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    }
#endif
    std::cout << "\x1b[?25l" << std::flush;
}

inline void restore() {
    std::cout << "\x1b[0m\x1b[?25h" << std::flush;
#ifdef _WIN32
    if (modeSaved) {
        SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), originalOutMode);
        SetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), originalInMode);
        CONSOLE_CURSOR_INFO cursor{1, TRUE};
        SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &cursor);
    }
#else
    if (modeSaved) {
        tcsetattr(STDIN_FILENO, TCSANOW, &originalTermios);
    }
#endif
}

inline void clear() {
    std::cout << "\x1b[2J\x1b[H";
}

inline void home() {
    std::cout << "\x1b[H";
}

inline int readKey() {
#ifdef _WIN32
    int ch = _getch();
    if (ch == 0 || ch == 224) {
        int extra = _getch();
        switch (extra) {
            case 72: return Key::Up;
            case 80: return Key::Down;
            case 75: return Key::Left;
            case 77: return Key::Right;
            case 83: return Key::Delete;
            case 71: return Key::Home;
            case 79: return Key::End;
            default: return extra;
        }
    }
    if (ch == 27) return Key::Escape;
    if (ch == 13) return Key::Enter;
    if (ch == 8) return Key::Backspace;
    if (ch == 9) return Key::Tab;
    return ch;
#else
    unsigned char ch = 0;
    if (read(STDIN_FILENO, &ch, 1) != 1) return 0;
    if (ch == 0x1b) {
        unsigned char seq[2]{};
        fd_set set;
        timeval tv{0, 50000};
        FD_ZERO(&set);
        FD_SET(STDIN_FILENO, &set);
        if (select(STDIN_FILENO + 1, &set, nullptr, nullptr, &tv) > 0) {
            if (read(STDIN_FILENO, &seq[0], 1) != 1) return Key::Escape;
            if (seq[0] == '[') {
                if (read(STDIN_FILENO, &seq[1], 1) != 1) return Key::Escape;
                switch (seq[1]) {
                    case 'A': return Key::Up;
                    case 'B': return Key::Down;
                    case 'C': return Key::Right;
                    case 'D': return Key::Left;
                    case '3': {
                        unsigned char tilde = 0;
                        read(STDIN_FILENO, &tilde, 1);
                        return Key::Delete;
                    }
                    case 'H': return Key::Home;
                    case 'F': return Key::End;
                    default: return Key::Escape;
                }
            }
        }
        return Key::Escape;
    }
    if (ch == 10 || ch == 13) return Key::Enter;
    if (ch == 127 || ch == 8) return Key::Backspace;
    if (ch == 9) return Key::Tab;
    return static_cast<int>(ch);
#endif
}

struct Guard {
    Guard() { init(); }
    ~Guard() { restore(); }
    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;
};

}  // namespace term
