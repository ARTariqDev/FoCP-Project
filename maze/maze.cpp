#include "maze.hpp"

#include <algorithm>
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

bool Maze::isWalkable(int row, int col) const {
    return at(row, col) != Cell::WALL;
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

    // 2. Always start from the top-right odd-indexed corner cell and carve it as FLOOR.
    start_ = {1, cols_ - 2};
    grid_[start_.row][start_.col] = Cell::FLOOR;

    // 3. Seed the frontier list with unvisited cells separated by 2 tiles.
    addFrontierNeighbors(start_.row, start_.col);

    // 4. Randomly pick frontier cells and connect each to one already-carved FLOOR neighbor.
    //    Connecting each new cell to exactly one visited cell guarantees a spanning tree
    //    with no isolated pockets and no loops.
    while (!frontier.empty()) {
        std::uniform_int_distribution<size_t> fDist(0, frontier.size() - 1);
        size_t idx = fDist(rng);
        GridPos current = frontier[idx];
        frontier[idx] = frontier.back();
        frontier.pop_back();

        // Collect all neighbors 2 tiles away that are already FLOOR.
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

            // Carve the frontier cell and the wall tile directly between them.
            grid_[current.row][current.col] = Cell::FLOOR;
            int wallRow = (current.row + neighbor.row) / 2;
            int wallCol = (current.col + neighbor.col) / 2;
            grid_[wallRow][wallCol] = Cell::FLOOR;

            addFrontierNeighbors(current.row, current.col);
        }
    }

    // 5. Place EXIT and CHEST tiles on reachable carved passages.
    placeExit();
    placeChests(chestCount);
}

void Maze::placeExit() {
    // BFS from start_ to find the farthest reachable FLOOR tile for the EXIT.
    std::vector<std::vector<int>> dist(rows_, std::vector<int>(cols_, -1));
    std::queue<GridPos> q;

    dist[start_.row][start_.col] = 0;
    q.push(start_);

    GridPos farthest = start_;
    int maxDist = 0;

    constexpr int dr[4] = {-1, 1, 0, 0};
    constexpr int dc[4] = {0, 0, -1, 1};

    while (!q.empty()) {
        GridPos cur = q.front();
        q.pop();

        int d = dist[cur.row][cur.col];
        if (d > maxDist) {
            maxDist = d;
            farthest = cur;
        }

        for (int i = 0; i < 4; ++i) {
            int nr = cur.row + dr[i];
            int nc = cur.col + dc[i];
            if (inBounds(nr, nc) && grid_[nr][nc] == Cell::FLOOR && dist[nr][nc] == -1) {
                dist[nr][nc] = d + 1;
                q.push({nr, nc});
            }
        }
    }

    exit_ = farthest;
    grid_[exit_.row][exit_.col] = Cell::EXIT;
}

void Maze::placeChests(int chestCount) {
    auto& rng = getRng();
    std::vector<GridPos> deadEnds;
    std::vector<GridPos> fallbackFloors;

    constexpr int dr[4] = {-1, 1, 0, 0};
    constexpr int dc[4] = {0, 0, -1, 1};

    for (int r = 1; r < rows_ - 1; ++r) {
        for (int c = 1; c < cols_ - 1; ++c) {
            GridPos pos{r, c};
            if (grid_[r][c] != Cell::FLOOR || pos == start_ || pos == exit_) {
                continue;
            }

            int wallNeighbors = 0;
            for (int i = 0; i < 4; ++i) {
                if (grid_[r + dr[i]][c + dc[i]] == Cell::WALL) {
                    ++wallNeighbors;
                }
            }

            if (wallNeighbors == 3) {
                deadEnds.push_back(pos);
            } else {
                fallbackFloors.push_back(pos);
            }
        }
    }

    std::shuffle(deadEnds.begin(), deadEnds.end(), rng);
    std::shuffle(fallbackFloors.begin(), fallbackFloors.end(), rng);

    totalChests_ = 0;
    for (const auto& pos : deadEnds) {
        if (totalChests_ >= chestCount) break;
        grid_[pos.row][pos.col] = Cell::CHEST;
        ++totalChests_;
    }
    for (const auto& pos : fallbackFloors) {
        if (totalChests_ >= chestCount) break;
        grid_[pos.row][pos.col] = Cell::CHEST;
        ++totalChests_;
    }
}
