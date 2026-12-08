#pragma once

#include <vector>

enum class Cell {
    WALL,
    FLOOR,
    CHEST,
    EXIT
};

struct GridPos {
    int row = 1;
    int col = 1;

    bool operator==(const GridPos& other) const {
        return row == other.row && col == other.col;
    }
    bool operator!=(const GridPos& other) const {
        return !(*this == other);
    }
};

class Maze {
public:
    Maze(int rows, int cols);

    // Generates a perfect maze (spanning tree) using Randomized Prim's algorithm,
    // then places EXIT at the farthest cell from start and CHESTs in dead ends.
    void generate(int chestCount = 5);

    int getRows() const { return rows_; }
    int getCols() const { return cols_; }

    Cell at(int row, int col) const;
    void set(int row, int col, Cell cell);

    bool inBounds(int row, int col) const;
    bool isWalkable(int row, int col) const;

    GridPos getStart() const { return start_; }
    GridPos getExit() const { return exit_; }
    int getTotalChests() const { return totalChests_; }

private:
    int rows_;
    int cols_;
    std::vector<std::vector<Cell>> grid_;
    GridPos start_;
    GridPos exit_;
    int totalChests_ = 0;

    void placeExit();
    void placeChests(int chestCount);
};
