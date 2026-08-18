#include "Sudoku.hpp"

#include <algorithm>
#include <numeric>

namespace {

bool findEmpty(const Sudoku::Grid& grid, int& row, int& col) {
    for (row = 0; row < Sudoku::Size; ++row) {
        for (col = 0; col < Sudoku::Size; ++col) {
            if (grid[row][col] == 0) {
                return true;
            }
        }
    }
    return false;
}

int clueTarget(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy: return 40;
        case Difficulty::Medium: return 32;
        case Difficulty::Hard: return 26;
        case Difficulty::Expert: return 22;
    }
    return 32;
}

}  // namespace

const char* Sudoku::difficultyName(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy: return "简单";
        case Difficulty::Medium: return "中等";
        case Difficulty::Hard: return "困难";
        case Difficulty::Expert: return "专家";
    }
    return "中等";
}

bool Sudoku::isSafe(const Grid& grid, int row, int col, int value) const {
    for (int i = 0; i < Size; ++i) {
        if (grid[row][i] == value || grid[i][col] == value) {
            return false;
        }
    }
    const int br = boxStart(row);
    const int bc = boxStart(col);
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (grid[br + r][bc + c] == value) {
                return false;
            }
        }
    }
    return true;
}

bool Sudoku::fillGrid(Grid& grid) {
    int row = 0;
    int col = 0;
    if (!findEmpty(grid, row, col)) {
        return true;
    }

    std::array<int, 9> digits{};
    std::iota(digits.begin(), digits.end(), 1);
    std::shuffle(digits.begin(), digits.end(), rng_);

    for (int digit : digits) {
        if (isSafe(grid, row, col, digit)) {
            grid[row][col] = digit;
            if (fillGrid(grid)) {
                return true;
            }
            grid[row][col] = 0;
        }
    }
    return false;
}

int Sudoku::countSolutions(Grid& grid, int limit) const {
    int row = 0;
    int col = 0;
    if (!findEmpty(grid, row, col)) {
        return 1;
    }

    int count = 0;
    for (int digit = 1; digit <= 9; ++digit) {
        if (isSafe(grid, row, col, digit)) {
            grid[row][col] = digit;
            count += countSolutions(grid, limit);
            grid[row][col] = 0;
            if (count >= limit) {
                return count;
            }
        }
    }
    return count;
}

void Sudoku::generate(Difficulty difficulty) {
    difficulty_ = difficulty;
    const int targetClues = clueTarget(difficulty);
    const int attempts = (difficulty == Difficulty::Expert || difficulty == Difficulty::Hard) ? 6 : 2;

    int bestClues = Size * Size + 1;
    Grid bestPuzzle{};
    Grid bestSolution{};

    auto tryRemove = [&](int pos) {
        const int r = pos / Size;
        const int c = pos % Size;
        if (grid_[r][c] == 0) {
            return false;
        }
        const int backup = grid_[r][c];
        grid_[r][c] = 0;
        Grid probe = grid_;
        if (countSolutions(probe, 2) != 1) {
            grid_[r][c] = backup;
            return false;
        }
        return true;
    };

    for (int attempt = 0; attempt < attempts; ++attempt) {
        notes_ = {};
        solution_ = {};
        fillGrid(solution_);
        grid_ = solution_;

        std::array<int, Size * Size> order{};
        std::iota(order.begin(), order.end(), 0);
        std::shuffle(order.begin(), order.end(), rng_);

        int clues = Size * Size;
        bool progress = true;
        while (clues > targetClues && progress) {
            progress = false;
            std::shuffle(order.begin(), order.end(), rng_);
            for (int pos : order) {
                if (clues <= targetClues) {
                    break;
                }
                if (tryRemove(pos)) {
                    --clues;
                    progress = true;
                }
            }
        }

        if (clues < bestClues) {
            bestClues = clues;
            bestPuzzle = grid_;
            bestSolution = solution_;
        }
        if (bestClues <= targetClues) {
            break;
        }
    }

    puzzle_ = bestPuzzle;
    grid_ = bestPuzzle;
    solution_ = bestSolution;
    notes_ = {};
}

void Sudoku::resetToPuzzle() {
    grid_ = puzzle_;
    notes_ = {};
}

int Sudoku::get(int row, int col) const {
    return grid_[row][col];
}

int Sudoku::solutionAt(int row, int col) const {
    return solution_[row][col];
}

bool Sudoku::isGiven(int row, int col) const {
    return puzzle_[row][col] != 0;
}

bool Sudoku::canEdit(int row, int col) const {
    return !isGiven(row, col);
}

bool Sudoku::place(int row, int col, int value) {
    if (!canEdit(row, col)) {
        return false;
    }
    if (value < 0 || value > 9) {
        return false;
    }
    grid_[row][col] = value;
    if (value != 0) {
        notes_[row][col].reset();
        clearDependentNotes(row, col, value);
    }
    return true;
}

bool Sudoku::hasConflict(int row, int col) const {
    const int value = grid_[row][col];
    if (value == 0) {
        return false;
    }
    for (int i = 0; i < Size; ++i) {
        if (i != col && grid_[row][i] == value) {
            return true;
        }
        if (i != row && grid_[i][col] == value) {
            return true;
        }
    }
    const int br = boxStart(row);
    const int bc = boxStart(col);
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            const int rr = br + r;
            const int cc = bc + c;
            if ((rr != row || cc != col) && grid_[rr][cc] == value) {
                return true;
            }
        }
    }
    return false;
}

bool Sudoku::matchesSolution(int row, int col) const {
    const int value = grid_[row][col];
    return value == 0 || value == solution_[row][col];
}

bool Sudoku::isSolved() const {
    for (int r = 0; r < Size; ++r) {
        for (int c = 0; c < Size; ++c) {
            if (grid_[r][c] != solution_[r][c]) {
                return false;
            }
        }
    }
    return true;
}

int Sudoku::remaining() const {
    int count = 0;
    for (int r = 0; r < Size; ++r) {
        for (int c = 0; c < Size; ++c) {
            if (grid_[r][c] == 0) {
                ++count;
            }
        }
    }
    return count;
}

void Sudoku::toggleNote(int row, int col, int digit) {
    if (!canEdit(row, col) || grid_[row][col] != 0) {
        return;
    }
    if (digit < 1 || digit > 9) {
        return;
    }
    notes_[row][col].flip(static_cast<std::size_t>(digit));
}

void Sudoku::clearNotes(int row, int col) {
    if (canEdit(row, col)) {
        notes_[row][col].reset();
    }
}

std::bitset<10> Sudoku::notes(int row, int col) const {
    return notes_[row][col];
}

void Sudoku::restoreCell(int row, int col, int value, const Notes& notes) {
    grid_[row][col] = value;
    notes_ = notes;
}

void Sudoku::clearDependentNotes(int row, int col, int digit) {
    for (int i = 0; i < Size; ++i) {
        notes_[row][i].reset(static_cast<std::size_t>(digit));
        notes_[i][col].reset(static_cast<std::size_t>(digit));
    }
    const int br = boxStart(row);
    const int bc = boxStart(col);
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            notes_[br + r][bc + c].reset(static_cast<std::size_t>(digit));
        }
    }
}
