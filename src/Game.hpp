#pragma once

#include "Sudoku.hpp"

#include <bitset>
#include <chrono>
#include <string>
#include <vector>

class Game {
public:
    void run();

private:
    enum class State { Menu, Difficulty, Playing, Win };

    struct Move {
        int row = 0;
        int col = 0;
        int oldValue = 0;
        int newValue = 0;
        Sudoku::Notes oldNotes{};
    };

    void showMenu();
    void showDifficulty();
    void startNewGame(Difficulty difficulty);
    void play();
    void showWin();
    void drawBoard() const;
    void handlePlayKey(int key);
    void moveCursor(int dr, int dc);
    void fillDigit(int digit);
    void clearCell();
    void useHint();
    void undo();
    void restartPuzzle();
    std::string formatTime() const;
    std::string notesText(int row, int col) const;

    Sudoku sudoku_;
    State state_{State::Menu};
    int cursorRow_ = 0;
    int cursorCol_ = 0;
    bool noteMode_ = false;
    int hintsUsed_ = 0;
    int mistakes_ = 0;
    std::vector<Move> history_;
    std::chrono::steady_clock::time_point startTime_{};
    bool running_ = true;
};
