#include "../maze.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <queue>

using namespace std;

// Maze generation settings
const int MIN_GRID_SIZE = 5;
const float LOOP_RATIO_MIN = 0.05f;
const float LOOP_RATIO_MAX = 0.10f;
const int MIN_CHEST_DIST = 6;
const int CHEST_SPREAD_WEIGHT = 3;

static const int DIR_ROW[4] = {-1, 1, 0, 0};
static const int DIR_COL[4] = {0, 0, -1, 1};
static const int CARVE_STEP_ROW[4] = {-2, 2, 0, 0};
static const int CARVE_STEP_COL[4] = {0, 0, -2, 2};

// =============================================================================
// Random helpers
// =============================================================================

static void seedRngOnce() {
    static bool seeded = false;
    if (!seeded) {
        srand((unsigned int)time(nullptr));
        seeded = true;
    }
}

static int randInt(int low, int high) {
    return low + rand() % (high - low + 1);
}

static float randFloat(float low, float high) {
    float t = (float)rand() / (float)RAND_MAX;
    return low + t * (high - low);
}

static void shufflePositions(vector<GridPos>& list) {
    for (int i = (int)list.size() - 1; i > 0; i--) {
        int j = randInt(0, i);
        swap(list[i], list[j]);
    }
}

// =============================================================================
// Maze basics
// =============================================================================

Maze::Maze(int rows, int cols) {
    // Prim's requires odd dimensions of at least 5x5
    if (rows % 2 == 0) rows++;
    if (cols % 2 == 0) cols++;
    if (rows < MIN_GRID_SIZE) rows = MIN_GRID_SIZE;
    if (cols < MIN_GRID_SIZE) cols = MIN_GRID_SIZE;

    rows_ = rows;
    cols_ = cols;
    grid_.assign(rows_, vector<Cell>(cols_, Cell::WALL));
}

bool Maze::inBounds(int row, int col) const {
    return row >= 0 && row < rows_ && col >= 0 && col < cols_;
}

Cell Maze::at(int row, int col) const {
    if (!inBounds(row, col)) return Cell::WALL;
    return grid_[row][col];
}

void Maze::set(int row, int col, Cell cell) {
    if (inBounds(row, col)) grid_[row][col] = cell;
}

bool Maze::isWalkable(int row, int col, bool exitUnlocked) const {
    Cell cell = at(row, col);
    if (cell == Cell::WALL) return false;
    if (cell == Cell::EXIT) return exitUnlocked;
    return true;
}

// =============================================================================
// Generation pipeline
// =============================================================================

void Maze::generate(int chestCount) {
    seedRngOnce();

    for (int row = 0; row < rows_; row++) {
        for (int col = 0; col < cols_; col++) {
            grid_[row][col] = Cell::WALL;
        }
    }

    vector<vector<bool>> inFrontier(rows_, vector<bool>(cols_, false));
    vector<GridPos> frontier;

    auto isInsideBorder = [&](int row, int col) {
        return row > 0 && row < rows_ - 1 && col > 0 && col < cols_ - 1;
    };

    auto addFrontier = [&](int row, int col) {
        for (int dir = 0; dir < 4; dir++) {
            int nextRow = row + CARVE_STEP_ROW[dir];
            int nextCol = col + CARVE_STEP_COL[dir];
            if (isInsideBorder(nextRow, nextCol) &&
                grid_[nextRow][nextCol] == Cell::WALL &&
                !inFrontier[nextRow][nextCol]) {
                inFrontier[nextRow][nextCol] = true;
                frontier.push_back({nextRow, nextCol});
            }
        }
    };

    // Player starts top-left, monster starts bottom-right
    start_ = {1, 1};
    monsterSpawn_ = {rows_ - 2, cols_ - 2};
    grid_[start_.row][start_.col] = Cell::FLOOR;
    addFrontier(start_.row, start_.col);

    // Randomized Prim's spanning tree
    while (!frontier.empty()) {
        int idx = randInt(0, (int)frontier.size() - 1);
        GridPos current = frontier[idx];
        frontier[idx] = frontier.back();
        frontier.pop_back();

        vector<GridPos> floorNeighbors;
        for (int dir = 0; dir < 4; dir++) {
            int nextRow = current.row + CARVE_STEP_ROW[dir];
            int nextCol = current.col + CARVE_STEP_COL[dir];
            if (isInsideBorder(nextRow, nextCol) && grid_[nextRow][nextCol] == Cell::FLOOR) {
                floorNeighbors.push_back({nextRow, nextCol});
            }
        }

        if (!floorNeighbors.empty()) {
            GridPos neighbor = floorNeighbors[randInt(0, (int)floorNeighbors.size() - 1)];
            int midRow = (current.row + neighbor.row) / 2;
            int midCol = (current.col + neighbor.col) / 2;
            grid_[current.row][current.col] = Cell::FLOOR;
            grid_[midRow][midCol] = Cell::FLOOR;
            addFrontier(current.row, current.col);
        }
    }

    addDeadEndLoops();

    vector<vector<int>> dist = computeDistances();
    placePerimeterExit(dist);
    placeCompulsoryChests(chestCount, dist);
}

void Maze::addDeadEndLoops() {
    seedRngOnce();

    auto countAdjacentWalls = [&](int row, int col) {
        int walls = 0;
        for (int dir = 0; dir < 4; dir++) {
            if (grid_[row + DIR_ROW[dir]][col + DIR_COL[dir]] == Cell::WALL) {
                walls++;
            }
        }
        return walls;
    };

    auto isCleanDividerWall = [&](int row, int col) {
        if (row <= 0 || row >= rows_ - 1 || col <= 0 || col >= cols_ - 1) return false;
        if (grid_[row][col] != Cell::WALL) return false;

        bool separatesVertical =
            grid_[row - 1][col] == Cell::FLOOR &&
            grid_[row + 1][col] == Cell::FLOOR &&
            grid_[row][col - 1] == Cell::WALL &&
            grid_[row][col + 1] == Cell::WALL;
        bool separatesHorizontal =
            grid_[row][col - 1] == Cell::FLOOR &&
            grid_[row][col + 1] == Cell::FLOOR &&
            grid_[row - 1][col] == Cell::WALL &&
            grid_[row + 1][col] == Cell::WALL;
        return separatesVertical || separatesHorizontal;
    };

    vector<vector<bool>> seen(rows_, vector<bool>(cols_, false));
    vector<GridPos> candidates;

    for (int row = 1; row < rows_ - 1; row++) {
        for (int col = 1; col < cols_ - 1; col++) {
            if (grid_[row][col] != Cell::FLOOR) continue;
            if (countAdjacentWalls(row, col) != 3) continue;

            for (int dir = 0; dir < 4; dir++) {
                int wallRow = row + DIR_ROW[dir];
                int wallCol = col + DIR_COL[dir];
                if (isCleanDividerWall(wallRow, wallCol) && !seen[wallRow][wallCol]) {
                    seen[wallRow][wallCol] = true;
                    candidates.push_back({wallRow, wallCol});
                }
            }
        }
    }

    shufflePositions(candidates);

    int targetLoops = 0;
    if (!candidates.empty()) {
        float ratio = randFloat(LOOP_RATIO_MIN, LOOP_RATIO_MAX);
        targetLoops = (int)round(candidates.size() * ratio);
        if (targetLoops < 1) targetLoops = 1;
    }

    loopsAdded_ = 0;
    for (int i = 0; i < (int)candidates.size() && loopsAdded_ < targetLoops; i++) {
        GridPos wall = candidates[i];
        if (isCleanDividerWall(wall.row, wall.col)) {
            grid_[wall.row][wall.col] = Cell::FLOOR;
            loopsAdded_++;
        }
    }
}

vector<vector<int>> Maze::computeDistances() const {
    vector<vector<int>> dist(rows_, vector<int>(cols_, -1));
    queue<GridPos> pending;
    dist[start_.row][start_.col] = 0;
    pending.push(start_);

    while (!pending.empty()) {
        GridPos current = pending.front();
        pending.pop();

        for (int dir = 0; dir < 4; dir++) {
            int nextRow = current.row + DIR_ROW[dir];
            int nextCol = current.col + DIR_COL[dir];
            if (inBounds(nextRow, nextCol) &&
                grid_[nextRow][nextCol] == Cell::FLOOR &&
                dist[nextRow][nextCol] == -1) {
                dist[nextRow][nextCol] = dist[current.row][current.col] + 1;
                pending.push({nextRow, nextCol});
            }
        }
    }
    return dist;
}

void Maze::placePerimeterExit(const vector<vector<int>>& dist) {
    GridPos best = {rows_ - 1, cols_ - 2};
    int bestDist = -1;

    auto consider = [&](int exitRow, int exitCol, int insideRow, int insideCol) {
        if (grid_[insideRow][insideCol] == Cell::FLOOR && dist[insideRow][insideCol] > bestDist) {
            bestDist = dist[insideRow][insideCol];
            best = {exitRow, exitCol};
        }
    };

    for (int col = 1; col < cols_ - 1; col++) {
        consider(0, col, 1, col);
        consider(rows_ - 1, col, rows_ - 2, col);
    }
    for (int row = 1; row < rows_ - 1; row++) {
        consider(row, 0, row, 1);
        consider(row, cols_ - 1, row, cols_ - 2);
    }

    exit_ = best;
    grid_[exit_.row][exit_.col] = Cell::EXIT;
}

void Maze::placeCompulsoryChests(int chestCount, const vector<vector<int>>& dist) {
    totalChests_ = 0;
    if (chestCount <= 0) return;

    seedRngOnce();

    int maxDist = 0;
    for (int row = 1; row < rows_ - 1; row++) {
        for (int col = 1; col < cols_ - 1; col++) {
            if (dist[row][col] > maxDist) maxDist = dist[row][col];
        }
    }

    int minSpawnDist = maxDist / 4;
    if (minSpawnDist < MIN_CHEST_DIST) {
        minSpawnDist = MIN_CHEST_DIST;
    }
    int highDist = (maxDist * 3) / 5;
    if (highDist < minSpawnDist) highDist = minSpawnDist;

    vector<GridPos> farDeadEnds;
    vector<GridPos> farTiles;
    vector<GridPos> fallback;

    for (int row = 1; row < rows_ - 1; row++) {
        for (int col = 1; col < cols_ - 1; col++) {
            GridPos pos = {row, col};
            bool reserved = (pos == start_ || pos == monsterSpawn_);
            if (grid_[row][col] != Cell::FLOOR || reserved || dist[row][col] <= 0) {
                continue;
            }

            int walls = 0;
            for (int dir = 0; dir < 4; dir++) {
                if (grid_[row + DIR_ROW[dir]][col + DIR_COL[dir]] == Cell::WALL) walls++;
            }

            bool nextToExit = (abs(row - exit_.row) + abs(col - exit_.col) == 1);
            if (walls == 3 && dist[row][col] >= minSpawnDist && !nextToExit) {
                farDeadEnds.push_back(pos);
            } else if (dist[row][col] >= highDist && !nextToExit) {
                farTiles.push_back(pos);
            } else if (dist[row][col] >= minSpawnDist) {
                fallback.push_back(pos);
            }
        }
    }

    shufflePositions(farDeadEnds);
    shufflePositions(farTiles);
    sort(fallback.begin(), fallback.end(), [&](GridPos a, GridPos b) {
        return dist[a.row][a.col] > dist[b.row][b.col];
    });

    vector<GridPos> chosen;
    auto pickFromPool = [&](vector<GridPos>& pool) {
        while ((int)chosen.size() < chestCount && !pool.empty()) {
            int bestIdx = 0;
            int bestScore = -1;

            for (int i = 0; i < (int)pool.size(); i++) {
                int minGap = 1000;
                for (int j = 0; j < (int)chosen.size(); j++) {
                    int gap = abs(pool[i].row - chosen[j].row) + abs(pool[i].col - chosen[j].col);
                    if (gap < minGap) minGap = gap;
                }

                int spawnDist = dist[pool[i].row][pool[i].col];
                int score = chosen.empty()
                    ? spawnDist
                    : minGap * CHEST_SPREAD_WEIGHT + spawnDist;
                if (score > bestScore) {
                    bestScore = score;
                    bestIdx = i;
                }
            }

            chosen.push_back(pool[bestIdx]);
            pool.erase(pool.begin() + bestIdx);
        }
    };

    pickFromPool(farDeadEnds);
    pickFromPool(farTiles);
    pickFromPool(fallback);

    for (GridPos pos : chosen) {
        grid_[pos.row][pos.col] = Cell::CHEST;
        totalChests_++;
    }
}
