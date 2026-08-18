#pragma once

#include <array>
#include <bitset>
#include <random>

enum class Difficulty { Easy, Medium, Hard, Expert };

class Sudoku {
public:
    static constexpr int Size = 9;
    using Grid = std::array<std::array<int, Size>, Size>;

    void generate(Difficulty difficulty);
    void resetToPuzzle();

    int get(int row, int col) const;
    int solutionAt(int row, int col) const;
    bool isGiven(int row, int col) const;
    bool canEdit(int row, int col) const;

    bool place(int row, int col, int value);
    bool hasConflict(int row, int col) const;
    bool matchesSolution(int row, int col) const;
    bool isSolved() const;
    int remaining() const;

    using Notes = std::array<std::array<std::bitset<10>, Size>, Size>;

    void toggleNote(int row, int col, int digit);
    void clearNotes(int row, int col);
    std::bitset<10> notes(int row, int col) const;
    Notes allNotes() const { return notes_; }
    void restoreCell(int row, int col, int value, const Notes& notes);

    Difficulty difficulty() const { return difficulty_; }
    static const char* difficultyName(Difficulty difficulty);
    const char* difficultyName() const { return difficultyName(difficulty_); }

private:
    bool fillGrid(Grid& grid);
    int countSolutions(Grid& grid, int limit) const;
    bool isSafe(const Grid& grid, int row, int col, int value) const;
    int boxStart(int index) const { return (index / 3) * 3; }
    void clearDependentNotes(int row, int col, int digit);

    Grid puzzle_{};
    Grid grid_{};
    Grid solution_{};
    std::array<std::array<std::bitset<10>, Size>, Size> notes_{};
    Difficulty difficulty_{Difficulty::Medium};
    mutable std::mt19937 rng_{std::random_device{}()};
};
