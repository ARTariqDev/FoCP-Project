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

    // Generates a spanning-tree maze via Randomized Prim's, carves 5%-10% post-generation
    // dead-end loops for escape routes, places a locked EXIT along the outer perimeter,
    // and places N compulsory CHESTs at dead ends / high-distance nodes away from spawn.
    void generate(int chestCount = 5);

    int getRows() const { return rows_; }
    int getCols() const { return cols_; }

    Cell at(int row, int col) const;
    void set(int row, int col, Cell cell);

    bool inBounds(int row, int col) const;
    bool isWalkable(int row, int col, bool exitUnlocked = false) const;

    GridPos getStart() const { return start_; }
    GridPos getMonsterSpawn() const { return monsterSpawn_; }
    GridPos getExit() const { return exit_; }
    int getTotalChests() const { return totalChests_; }
    int getLoopsAdded() const { return loopsAdded_; }

private:
    int rows_;
    int cols_;
    std::vector<std::vector<Cell>> grid_;
    GridPos start_;
    GridPos monsterSpawn_;
    GridPos exit_;
    int totalChests_ = 0;
    int loopsAdded_ = 0;

    void addDeadEndLoops();
    std::vector<std::vector<int>> computeDistances() const;
    void placePerimeterExit(const std::vector<std::vector<int>>& dist);
    void placeCompulsoryChests(int chestCount, const std::vector<std::vector<int>>& dist);
};
