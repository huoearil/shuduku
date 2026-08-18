#include "Game.hpp"

#include "Console.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>

namespace {

bool isDigitKey(int key, int& digit) {
    if (key >= '1' && key <= '9') {
        digit = key - '0';
        return true;
    }
    return false;
}

bool isClearKey(int key) {
    return key == '0' || key == 'x' || key == 'X' || key == ' ' ||
           key == term::Key::Backspace || key == term::Key::Delete;
}

const char* top = "╔═══╤═══╤═══╦═══╤═══╤═══╦═══╤═══╤═══╗";
const char* midThin = "╟───┼───┼───╫───┼───┼───╫───┼───┼───╢";
const char* midThick = "╠═══╪═══╪═══╬═══╪═══╪═══╬═══╪═══╪═══╣";
const char* bottom = "╚═══╧═══╧═══╩═══╧═══╧═══╩═══╧═══╧═══╝";

}  // namespace

void Game::run() {
    term::Guard console;
    while (running_) {
        switch (state_) {
            case State::Menu:
                showMenu();
                break;
            case State::Difficulty:
                showDifficulty();
                break;
            case State::Playing:
                play();
                break;
            case State::Win:
                showWin();
                break;
        }
    }
    term::clear();
}

void Game::showMenu() {
    term::clear();
    std::cout << "\n\n";
    std::cout << "              " << term::bold << term::brightCyan
              << "数  独" << term::reset << "\n";
    std::cout << "          " << term::dim << "初始版本 shuduku  ·  纯 C++" << term::reset << "\n\n";
    std::cout << "              " << term::brightWhite << "[ 1 ]" << term::reset
              << "  新游戏\n";
    std::cout << "              " << term::brightWhite << "[ 2 ]" << term::reset
              << "  退出\n\n";
    std::cout << "          " << term::dim << "方向键选择，或直接按数字。" << term::reset
              << std::flush;

    const int key = term::readKey();
    if (key == '1' || key == term::Key::Enter) {
        state_ = State::Difficulty;
    } else if (key == '2' || key == 'q' || key == 'Q' || key == term::Key::Escape) {
        running_ = false;
    }
}

void Game::showDifficulty() {
    term::clear();
    std::cout << "\n\n";
    std::cout << "              " << term::bold << term::brightYellow << "选择难度"
              << term::reset << "\n\n";
    std::cout << "              " << term::brightGreen << "[ 1 ]  简单"
              << term::reset << term::dim << "   线索较多，适合入门\n" << term::reset;
    std::cout << "              " << term::brightCyan << "[ 2 ]  中等"
              << term::reset << term::dim << "   需要一些推理\n" << term::reset;
    std::cout << "              " << term::brightYellow << "[ 3 ]  困难"
              << term::reset << term::dim << "   空格更多，更有挑战\n" << term::reset;
    std::cout << "              " << term::brightRed << "[ 4 ]  专家"
              << term::reset << term::dim << "   最少线索，硬核推理\n\n" << term::reset;
    std::cout << "              " << term::brightWhite << "[ 0 ]  返回菜单"
              << term::reset << std::flush;

    const int key = term::readKey();
    if (key == '1') {
        startNewGame(Difficulty::Easy);
    } else if (key == '2') {
        startNewGame(Difficulty::Medium);
    } else if (key == '3') {
        startNewGame(Difficulty::Hard);
    } else if (key == '4') {
        startNewGame(Difficulty::Expert);
    } else if (key == '0' || key == 'q' || key == 'Q' || key == term::Key::Escape) {
        state_ = State::Menu;
    }
}

void Game::startNewGame(Difficulty difficulty) {
    term::clear();
    std::cout << "\n\n              " << term::brightCyan << "正在生成唯一解谜题..."
              << term::reset << std::flush;
    sudoku_.generate(difficulty);
    cursorRow_ = 0;
    cursorCol_ = 0;
    noteMode_ = false;
    hintsUsed_ = 0;
    mistakes_ = 0;
    history_.clear();
    startTime_ = std::chrono::steady_clock::now();
    state_ = State::Playing;
}

void Game::play() {
    drawBoard();
    const int key = term::readKey();
    handlePlayKey(key);
    if (state_ == State::Playing && sudoku_.isSolved()) {
        state_ = State::Win;
    }
}

void Game::showWin() {
    term::clear();
    std::cout << "\n\n";
    std::cout << "              " << term::bold << term::brightYellow
              << "★  恭喜通关  ★" << term::reset << "\n\n";
    std::cout << "              难度  " << term::brightCyan << sudoku_.difficultyName()
              << term::reset << "\n";
    std::cout << "              用时  " << term::brightGreen << formatTime()
              << term::reset << "\n";
    std::cout << "              提示  " << hintsUsed_ << " 次\n";
    std::cout << "              失误  " << mistakes_ << " 次\n\n";
    std::cout << "          " << term::dim << "按任意键返回菜单" << term::reset
              << std::flush;
    term::readKey();
    state_ = State::Menu;
}

void Game::drawBoard() const {
    term::clear();

    std::cout << "  " << term::bold << term::brightCyan << "数独" << term::reset
              << "   难度 " << term::brightYellow << sudoku_.difficultyName()
              << term::reset << "   用时 " << term::brightWhite << formatTime()
              << term::reset << "   剩余 " << sudoku_.remaining()
              << "   失误 " << (mistakes_ > 0 ? term::brightRed : term::dim)
              << mistakes_ << term::reset << "\n";

    if (noteMode_) {
        std::cout << "  " << term::bgYellow << term::black << " 笔记模式 "
                  << term::reset << "  按 1-9 标记候选，Tab 退出\n";
    } else {
        std::cout << "  " << term::dim << "填数模式" << term::reset
                  << "    Tab 切换笔记，H 提示，U 撤销\n";
    }

    std::cout << "    " << term::dim << "1   2   3   4   5   6   7   8   9"
              << term::reset << "\n";
    const char* help[] = {
        "  操作说明",
        "  ←↑↓→ / WASD  移动光标",
        "  1-9           填入数字",
        "  0 / X / Del   清除格子",
        "  Tab           笔记模式",
        "  H             提示一格",
        "  U / Z         撤销",
        "  R             重开本题",
        "  N             新开一局",
        "  Esc / Q       返回菜单",
    };
    const int helpCount = static_cast<int>(sizeof(help) / sizeof(help[0]));
    int helpIndex = 0;
    auto printHelp = [&]() {
        if (helpIndex < helpCount) {
            std::cout << term::dim << help[helpIndex++] << term::reset;
        }
    };

    std::cout << "  " << term::brightBlack << top << term::reset;
    printHelp();

    for (int r = 0; r < Sudoku::Size; ++r) {
        if (r > 0) {
            std::cout << "\n  " << term::brightBlack
                      << ((r % 3 == 0) ? midThick : midThin) << term::reset;
            printHelp();
        }

        std::cout << "\n " << term::dim << static_cast<char>('A' + r) << term::reset
                  << term::brightBlack << "║" << term::reset;

        for (int c = 0; c < Sudoku::Size; ++c) {
            const bool cursor = (r == cursorRow_ && c == cursorCol_);
            const int value = sudoku_.get(r, c);
            const int focusValue = sudoku_.get(cursorRow_, cursorCol_);
            const bool sameNumber = (value != 0 && value == focusValue && !cursor);
            const bool given = sudoku_.isGiven(r, c);
            const bool conflict = sudoku_.hasConflict(r, c);
            const bool wrong = value != 0 && !sudoku_.matchesSolution(r, c);
            const bool hasNotes = sudoku_.notes(r, c).any();

            std::string color;
            if (cursor) {
                color += term::bgBrightYellow;
                color += term::black;
                color += term::bold;
            } else if (conflict || wrong) {
                color += term::brightRed;
                color += term::bold;
            } else if (sameNumber) {
                color += term::bgBrightBlack;
                color += term::brightCyan;
            } else if (given) {
                color += term::brightWhite;
                color += term::bold;
            } else if (value != 0) {
                color += term::brightGreen;
            } else if (hasNotes) {
                color += term::dim;
            }

            std::cout << color;
            if (value != 0) {
                std::cout << " " << value << " ";
            } else if (hasNotes) {
                std::cout << " · ";
            } else {
                std::cout << "   ";
            }
            std::cout << term::reset;

            const char* sep = ((c + 1) % 3 == 0) ? "║" : "│";
            std::cout << term::brightBlack << sep << term::reset;
        }
        printHelp();
    }

    std::cout << "\n  " << term::brightBlack << bottom << term::reset << "\n\n";

    const int value = sudoku_.get(cursorRow_, cursorCol_);
    std::cout << "  当前 " << term::brightCyan
              << static_cast<char>('A' + cursorRow_) << (cursorCol_ + 1)
              << term::reset;
    if (sudoku_.isGiven(cursorRow_, cursorCol_)) {
        std::cout << "  " << term::dim << "题目数字，不可修改" << term::reset;
    } else if (value != 0) {
        std::cout << "  已填 " << value;
        if (!sudoku_.matchesSolution(cursorRow_, cursorCol_) ||
            sudoku_.hasConflict(cursorRow_, cursorCol_)) {
            std::cout << "  " << term::brightRed << "有误" << term::reset;
        }
    } else {
        const std::string notes = notesText(cursorRow_, cursorCol_);
        if (!notes.empty()) {
            std::cout << "  候选 " << term::dim << notes << term::reset;
        } else {
            std::cout << "  " << term::dim << "空格" << term::reset;
        }
    }
    std::cout << "\n" << std::flush;
}

void Game::handlePlayKey(int key) {
    int digit = 0;
    if (key == term::Key::Up || key == 'w' || key == 'W') {
        moveCursor(-1, 0);
    } else if (key == term::Key::Down || key == 's' || key == 'S') {
        moveCursor(1, 0);
    } else if (key == term::Key::Left || key == 'a' || key == 'A') {
        moveCursor(0, -1);
    } else if (key == term::Key::Right || key == 'd' || key == 'D') {
        moveCursor(0, 1);
    } else if (key == term::Key::Home) {
        cursorCol_ = 0;
    } else if (key == term::Key::End) {
        cursorCol_ = Sudoku::Size - 1;
    } else if (isDigitKey(key, digit)) {
        fillDigit(digit);
    } else if (isClearKey(key)) {
        clearCell();
    } else if (key == term::Key::Tab || key == 'p' || key == 'P') {
        noteMode_ = !noteMode_;
    } else if (key == 'h' || key == 'H') {
        useHint();
    } else if (key == 'u' || key == 'U' || key == 'z' || key == 'Z') {
        undo();
    } else if (key == 'r' || key == 'R') {
        restartPuzzle();
    } else if (key == 'n' || key == 'N') {
        startNewGame(sudoku_.difficulty());
    } else if (key == 'q' || key == 'Q' || key == term::Key::Escape) {
        state_ = State::Menu;
    }
}

void Game::moveCursor(int dr, int dc) {
    cursorRow_ = (cursorRow_ + dr + Sudoku::Size) % Sudoku::Size;
    cursorCol_ = (cursorCol_ + dc + Sudoku::Size) % Sudoku::Size;
}

void Game::fillDigit(int digit) {
    if (!sudoku_.canEdit(cursorRow_, cursorCol_)) {
        return;
    }

    if (noteMode_) {
        if (sudoku_.get(cursorRow_, cursorCol_) != 0) {
            return;
        }
        Move move;
        move.row = cursorRow_;
        move.col = cursorCol_;
        move.oldNotes = sudoku_.allNotes();
        sudoku_.toggleNote(cursorRow_, cursorCol_, digit);
        history_.push_back(move);
        return;
    }

    const int oldValue = sudoku_.get(cursorRow_, cursorCol_);
    if (oldValue == digit) {
        return;
    }

    Move move;
    move.row = cursorRow_;
    move.col = cursorCol_;
    move.oldValue = oldValue;
    move.newValue = digit;
    move.oldNotes = sudoku_.allNotes();
    sudoku_.place(cursorRow_, cursorCol_, digit);
    history_.push_back(move);

    if (sudoku_.hasConflict(cursorRow_, cursorCol_) ||
        !sudoku_.matchesSolution(cursorRow_, cursorCol_)) {
        ++mistakes_;
    }
}

void Game::clearCell() {
    if (!sudoku_.canEdit(cursorRow_, cursorCol_)) {
        return;
    }
    const int oldValue = sudoku_.get(cursorRow_, cursorCol_);
    const auto oldNotes = sudoku_.notes(cursorRow_, cursorCol_);
    if (oldValue == 0 && !oldNotes.any()) {
        return;
    }

    Move move;
    move.row = cursorRow_;
    move.col = cursorCol_;
    move.oldValue = oldValue;
    move.newValue = 0;
    move.oldNotes = sudoku_.allNotes();
    sudoku_.place(cursorRow_, cursorCol_, 0);
    sudoku_.clearNotes(cursorRow_, cursorCol_);
    history_.push_back(move);
}

void Game::useHint() {
    if (!sudoku_.canEdit(cursorRow_, cursorCol_)) {
        return;
    }
    const int answer = sudoku_.solutionAt(cursorRow_, cursorCol_);
    const int oldValue = sudoku_.get(cursorRow_, cursorCol_);
    if (oldValue == answer) {
        return;
    }

    Move move;
    move.row = cursorRow_;
    move.col = cursorCol_;
    move.oldValue = oldValue;
    move.newValue = answer;
    move.oldNotes = sudoku_.allNotes();
    sudoku_.place(cursorRow_, cursorCol_, answer);
    history_.push_back(move);
    ++hintsUsed_;
}

void Game::undo() {
    if (history_.empty()) {
        return;
    }
    const Move move = history_.back();
    history_.pop_back();
    sudoku_.restoreCell(move.row, move.col, move.oldValue, move.oldNotes);
}

void Game::restartPuzzle() {
    sudoku_.resetToPuzzle();
    history_.clear();
    noteMode_ = false;
    hintsUsed_ = 0;
    mistakes_ = 0;
    startTime_ = std::chrono::steady_clock::now();
}

std::string Game::formatTime() const {
    const auto elapsed = std::chrono::steady_clock::now() - startTime_;
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(elapsed).count();
    const int mm = static_cast<int>(seconds / 60);
    const int ss = static_cast<int>(seconds % 60);
    std::ostringstream out;
    out << std::setw(2) << std::setfill('0') << mm << ":"
        << std::setw(2) << std::setfill('0') << ss;
    return out.str();
}

std::string Game::notesText(int row, int col) const {
    const auto bits = sudoku_.notes(row, col);
    std::string text;
    for (int d = 1; d <= 9; ++d) {
        if (bits.test(static_cast<std::size_t>(d))) {
            if (!text.empty()) {
                text += ' ';
            }
            text += static_cast<char>('0' + d);
        }
    }
    return text;
}
