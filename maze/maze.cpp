#include "maze.hpp"

#include <algorithm>
#include <cmath>
#include <queue>
#include <random>

namespace {
std::mt19937& getRng() {
    static std::random_device rd;
    static std::mt19937 rng(rd());
    return rng;
}
} // namespace

Maze::Maze(int rows, int cols) {
    // Prim's grid requires odd dimensions >= 5 so odd-indexed rooms are separated by 1-tile walls.
    rows_ = std::max(5, (rows % 2 == 0) ? rows + 1 : rows);
    cols_ = std::max(5, (cols % 2 == 0) ? cols + 1 : cols);
    grid_.assign(rows_, std::vector<Cell>(cols_, Cell::WALL));
}

bool Maze::inBounds(int row, int col) const {
    return row >= 0 && row < rows_ && col >= 0 && col < cols_;
}

Cell Maze::at(int row, int col) const {
    if (!inBounds(row, col)) return Cell::WALL;
    return grid_[row][col];
}

void Maze::set(int row, int col, Cell cell) {
    if (inBounds(row, col)) {
        grid_[row][col] = cell;
    }
}

bool Maze::isWalkable(int row, int col, bool exitUnlocked) const {
    Cell c = at(row, col);
    if (c == Cell::WALL) return false;
    if (c == Cell::EXIT) return exitUnlocked;
    return true;
}

void Maze::generate(int chestCount) {
    auto& rng = getRng();

    // 1. Fill the entire 2D grid with WALL cells.
    for (int r = 0; r < rows_; ++r) {
        std::fill(grid_[r].begin(), grid_[r].end(), Cell::WALL);
    }

    std::vector<std::vector<bool>> inFrontier(rows_, std::vector<bool>(cols_, false));
    std::vector<GridPos> frontier;

    constexpr int dRow[4] = {-2, 2, 0, 0};
    constexpr int dCol[4] = {0, 0, -2, 2};

    auto addFrontierNeighbors = [&](int r, int c) {
        for (int i = 0; i < 4; ++i) {
            int nr = r + dRow[i];
            int nc = c + dCol[i];
            if (nr > 0 && nr < rows_ - 1 && nc > 0 && nc < cols_ - 1) {
                if (grid_[nr][nc] == Cell::WALL && !inFrontier[nr][nc]) {
                    inFrontier[nr][nc] = true;
                    frontier.push_back({nr, nc});
                }
            }
        }
    };

    // 2. Always start player from top-left odd corner (1, 1) and place monster spawn at
    //    opposite bottom-right odd corner (rows - 2, cols - 2).
    start_ = {1, 1};
    monsterSpawn_ = {rows_ - 2, cols_ - 2};
    grid_[start_.row][start_.col] = Cell::FLOOR;

    // 3. Seed the frontier list with unvisited cells separated by 2 tiles.
    addFrontierNeighbors(start_.row, start_.col);

    // 4. Carve a spanning tree with Randomized Prim's (zero isolated pockets).
    while (!frontier.empty()) {
        std::uniform_int_distribution<size_t> fDist(0, frontier.size() - 1);
        size_t idx = fDist(rng);
        GridPos current = frontier[idx];
        frontier[idx] = frontier.back();
        frontier.pop_back();

        std::vector<GridPos> carvedNeighbors;
        carvedNeighbors.reserve(4);
        for (int i = 0; i < 4; ++i) {
            int nr = current.row + dRow[i];
            int nc = current.col + dCol[i];
            if (nr > 0 && nr < rows_ - 1 && nc > 0 && nc < cols_ - 1) {
                if (grid_[nr][nc] == Cell::FLOOR) {
                    carvedNeighbors.push_back({nr, nc});
                }
            }
        }

        if (!carvedNeighbors.empty()) {
            std::uniform_int_distribution<size_t> nDist(0, carvedNeighbors.size() - 1);
            GridPos neighbor = carvedNeighbors[nDist(rng)];

            grid_[current.row][current.col] = Cell::FLOOR;
            int wallRow = (current.row + neighbor.row) / 2;
            int wallCol = (current.col + neighbor.col) / 2;
            grid_[wallRow][wallCol] = Cell::FLOOR;

            addFrontierNeighbors(current.row, current.col);
        }
    }

    // 5. Post-Generation Loops: remove 5%-10% of dead-end interior walls so players have
    //    alternate escape routes around corridor-blocking monsters.
    addDeadEndLoops();

    // 6. Compute shortest-path distances from spawn on the final looped maze, then place
    //    the locked outer-perimeter EXIT and N compulsory CHESTs.
    auto dist = computeDistances();
    placePerimeterExit(dist);
    placeCompulsoryChests(chestCount, dist);
}

void Maze::addDeadEndLoops() {
    auto& rng = getRng();
    constexpr int dr[4] = {-1, 1, 0, 0};
    constexpr int dc[4] = {0, 0, -1, 1};

    auto isCleanLoopWall = [&](int r, int c) -> bool {
        if (r <= 0 || r >= rows_ - 1 || c <= 0 || c >= cols_ - 1) return false;
        if (grid_[r][c] != Cell::WALL) return false;

        // Carve only walls cleanly separating two opposite FLOOR tiles while keeping
        // perpendicular tiles as WALL so corridors stay 1 tile wide (no 2x2 plazas).
        bool verticalBridge = (grid_[r - 1][c] == Cell::FLOOR && grid_[r + 1][c] == Cell::FLOOR &&
                               grid_[r][c - 1] == Cell::WALL  && grid_[r][c + 1] == Cell::WALL);
        bool horizontalBridge = (grid_[r][c - 1] == Cell::FLOOR && grid_[r][c + 1] == Cell::FLOOR &&
                                 grid_[r - 1][c] == Cell::WALL  && grid_[r + 1][c] == Cell::WALL);
        return verticalBridge || horizontalBridge;
    };

    // Gather all interior walls directly bordering dead-end FLOOR cells.
    std::vector<std::vector<bool>> seen(rows_, std::vector<bool>(cols_, false));
    std::vector<GridPos> deadEndWalls;

    for (int r = 1; r < rows_ - 1; ++r) {
        for (int c = 1; c < cols_ - 1; ++c) {
            if (grid_[r][c] != Cell::FLOOR) continue;

            int wallCount = 0;
            for (int i = 0; i < 4; ++i) {
                if (grid_[r + dr[i]][c + dc[i]] == Cell::WALL) {
                    ++wallCount;
                }
            }
            if (wallCount != 3) continue; // Not a dead end.

            for (int i = 0; i < 4; ++i) {
                int wr = r + dr[i];
                int wc = c + dc[i];
                if (isCleanLoopWall(wr, wc) && !seen[wr][wc]) {
                    seen[wr][wc] = true;
                    deadEndWalls.push_back({wr, wc});
                }
            }
        }
    }

    std::shuffle(deadEndWalls.begin(), deadEndWalls.end(), rng);

    std::uniform_real_distribution<double> ratioDist(0.05, 0.10);
    int targetLoops = deadEndWalls.empty()
        ? 0
        : std::max(1, static_cast<int>(std::round(deadEndWalls.size() * ratioDist(rng))));

    loopsAdded_ = 0;
    for (const auto& wall : deadEndWalls) {
        if (loopsAdded_ >= targetLoops) break;
        // Re-check in case a nearby carved wall changed local geometry.
        if (isCleanLoopWall(wall.row, wall.col)) {
            grid_[wall.row][wall.col] = Cell::FLOOR;
            ++loopsAdded_;
        }
    }
}

std::vector<std::vector<int>> Maze::computeDistances() const {
    std::vector<std::vector<int>> dist(rows_, std::vector<int>(cols_, -1));
    std::queue<GridPos> q;

    dist[start_.row][start_.col] = 0;
    q.push(start_);

    constexpr int dr[4] = {-1, 1, 0, 0};
    constexpr int dc[4] = {0, 0, -1, 1};

    while (!q.empty()) {
        GridPos cur = q.front();
        q.pop();
        int d = dist[cur.row][cur.col];

        for (int i = 0; i < 4; ++i) {
            int nr = cur.row + dr[i];
            int nc = cur.col + dc[i];
            if (inBounds(nr, nc) && grid_[nr][nc] == Cell::FLOOR && dist[nr][nc] == -1) {
                dist[nr][nc] = d + 1;
                q.push({nr, nc});
            }
        }
    }
    return dist;
}

void Maze::placePerimeterExit(const std::vector<std::vector<int>>& dist) {
    // Choose an outer-perimeter wall cell directly bordering the farthest reachable interior FLOOR.
    GridPos bestExit{rows_ - 1, cols_ - 2};
    int bestDist = -1;

    auto consider = [&](int perimRow, int perimCol, int innerRow, int innerCol) {
        if (grid_[innerRow][innerCol] == Cell::FLOOR && dist[innerRow][innerCol] > bestDist) {
            bestDist = dist[innerRow][innerCol];
            bestExit = {perimRow, perimCol};
        }
    };

    // Top and bottom outer perimeters (excluding corners).
    for (int c = 1; c < cols_ - 1; ++c) {
        consider(0, c, 1, c);
        consider(rows_ - 1, c, rows_ - 2, c);
    }
    // Left and right outer perimeters (excluding corners).
    for (int r = 1; r < rows_ - 1; ++r) {
        consider(r, 0, r, 1);
        consider(r, cols_ - 1, r, cols_ - 2);
    }

    exit_ = bestExit;
    grid_[exit_.row][exit_.col] = Cell::EXIT;
}

void Maze::placeCompulsoryChests(int chestCount, const std::vector<std::vector<int>>& dist) {
    totalChests_ = 0;
    if (chestCount <= 0) return;

    auto& rng = getRng();
    constexpr int dr[4] = {-1, 1, 0, 0};
    constexpr int dc[4] = {0, 0, -1, 1};

    int maxDist = 0;
    for (int r = 1; r < rows_ - 1; ++r) {
        for (int c = 1; c < cols_ - 1; ++c) {
            maxDist = std::max(maxDist, dist[r][c]);
        }
    }
    int minSpawnDist = std::max(6, maxDist / 4);
    int highDistThreshold = std::max(minSpawnDist, (maxDist * 3) / 5);

    auto isAdjacentToExit = [&](int r, int c) -> bool {
        return std::abs(r - exit_.row) + std::abs(c - exit_.col) == 1;
    };

    std::vector<GridPos> farDeadEnds;
    std::vector<GridPos> highDistNodes;
    std::vector<GridPos> fallbackNodes;

    for (int r = 1; r < rows_ - 1; ++r) {
        for (int c = 1; c < cols_ - 1; ++c) {
            GridPos pos{r, c};
            if (grid_[r][c] != Cell::FLOOR || pos == start_ || pos == monsterSpawn_ || dist[r][c] <= 0) {
                continue;
            }

            int wallNeighbors = 0;
            for (int i = 0; i < 4; ++i) {
                if (grid_[r + dr[i]][c + dc[i]] == Cell::WALL) {
                    ++wallNeighbors;
                }
            }

            if (wallNeighbors == 3 && dist[r][c] >= minSpawnDist && !isAdjacentToExit(r, c)) {
                farDeadEnds.push_back(pos);
            } else if (dist[r][c] >= highDistThreshold && !isAdjacentToExit(r, c)) {
                highDistNodes.push_back(pos);
            } else if (dist[r][c] >= minSpawnDist) {
                fallbackNodes.push_back(pos);
            }
        }
    }

    // Shuffle first for variety, then pick candidates well-distributed across the maze.
    std::shuffle(farDeadEnds.begin(), farDeadEnds.end(), rng);
    std::shuffle(highDistNodes.begin(), highDistNodes.end(), rng);
    std::sort(fallbackNodes.begin(), fallbackNodes.end(), [&](GridPos a, GridPos b) {
        return dist[a.row][a.col] > dist[b.row][b.col];
    });

    std::vector<GridPos> chosen;
    auto pickFromPool = [&](std::vector<GridPos>& pool) {
        while (static_cast<int>(chosen.size()) < chestCount && !pool.empty()) {
            // Prefer candidates farther from already-chosen chests + farther from spawn.
            size_t bestIdx = 0;
            int bestScore = -1;
            for (size_t i = 0; i < pool.size(); ++i) {
                int minSpacing = 1000;
                for (const auto& prev : chosen) {
                    int manhattan = std::abs(pool[i].row - prev.row) + std::abs(pool[i].col - prev.col);
                    minSpacing = std::min(minSpacing, manhattan);
                }
                int score = (chosen.empty() ? dist[pool[i].row][pool[i].col] : minSpacing * 3 + dist[pool[i].row][pool[i].col]);
                if (score > bestScore) {
                    bestScore = score;
                    bestIdx = i;
                }
            }
            chosen.push_back(pool[bestIdx]);
            pool.erase(pool.begin() + static_cast<std::ptrdiff_t>(bestIdx));
        }
    };

    pickFromPool(farDeadEnds);
    pickFromPool(highDistNodes);
    pickFromPool(fallbackNodes);

    totalChests_ = 0;
    for (const auto& pos : chosen) {
        grid_[pos.row][pos.col] = Cell::CHEST;
        ++totalChests_;
    }
}
