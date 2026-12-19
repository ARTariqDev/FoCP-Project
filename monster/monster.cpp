#include "monster.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <queue>

using namespace std;

static void seedMonsterRngOnce() {
    static bool seeded = false;
    if (!seeded) {
        srand((unsigned int)time(nullptr));
        seeded = true;
    }
}

static Vector2 gridToCenter(GridPos cell, float tileSize) {
    return {(cell.col + 0.5f) * tileSize, (cell.row + 0.5f) * tileSize};
}

static GridPos worldToGrid(Vector2 pos, float tileSize) {
    return {(int)floorf(pos.y / tileSize), (int)floorf(pos.x / tileSize)};
}

static float dist2D(float dx, float dy) {
    return sqrtf(dx * dx + dy * dy);
}

static Vector2 facingToVec(MonsterFacing facing) {
    if (facing == MonsterFacing::UP) return {0.0f, -1.0f};
    if (facing == MonsterFacing::RIGHT) return {1.0f, 0.0f};
    if (facing == MonsterFacing::LEFT) return {-1.0f, 0.0f};
    return {0.0f, 1.0f};
}

const char* Monster::stateName(MonsterState s) {
    if (s == MonsterState::SEARCHING) return "SEARCHING";
    if (s == MonsterState::ALERTED) return "ALERTED";
    if (s == MonsterState::CHASE) return "CHASE";
    if (s == MonsterState::LURE) return "LURE";
    if (s == MonsterState::JUMPSCARE) return "JUMPSCARE";
    return "UNKNOWN";
}

void Monster::reset(const Maze& maze, float tileSize) {
    GridPos spawn = maze.getMonsterSpawn();
    pos_ = gridToCenter(spawn, tileSize);
    state_ = MonsterState::SEARCHING;
    facing_ = MonsterFacing::UP;
    moving_ = false;
    animFrame_ = 0;
    animTimer_ = 0.0f;

    path_.clear();
    pathIndex_ = 0;
    targetCell_ = spawn;
    lastPathGoal_ = {-1, -1};

    alertPending_ = false;
    alertCell_ = spawn;
    hasSearchTarget_ = false;
    searchCell_ = spawn;
}

void Monster::triggerAlert(GridPos cell) {
    alertPending_ = true;
    alertCell_ = cell;
}

vector<GridPos> Monster::computeBfsPath(const Maze& maze, GridPos start, GridPos goal) {
    if (start == goal) return {start};

    int rows = maze.getRows();
    int cols = maze.getCols();
    if (!maze.inBounds(start.row, start.col) || !maze.inBounds(goal.row, goal.col)) return {};

    vector<vector<bool>> visited(rows, vector<bool>(cols, false));
    vector<vector<GridPos>> parent(rows, vector<GridPos>(cols, {-1, -1}));
    queue<GridPos> q;

    visited[start.row][start.col] = true;
    q.push(start);

    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};
    bool found = false;

    while (!q.empty()) {
        GridPos cur = q.front();
        q.pop();

        if (cur == goal) {
            found = true;
            break;
        }

        for (int i = 0; i < 4; i++) {
            int nr = cur.row + dr[i];
            int nc = cur.col + dc[i];
            if (!maze.inBounds(nr, nc) || visited[nr][nc]) continue;
            if (!maze.isWalkable(nr, nc, false)) continue;

            visited[nr][nc] = true;
            parent[nr][nc] = cur;
            q.push({nr, nc});
        }
    }

    if (!found) return {};

    vector<GridPos> path;
    for (GridPos cur = goal; cur.row != -1; cur = parent[cur.row][cur.col]) {
        path.push_back(cur);
        if (cur == start) break;
    }
    reverse(path.begin(), path.end());
    return path;
}

bool Monster::checkLineOfSight(const Maze& maze, Vector2 from, Vector2 to, float tileSize, float maxRangePx) {
    float dx = to.x - from.x;
    float dy = to.y - from.y;
    float dist = dist2D(dx, dy);
    if (dist > maxRangePx) return false;
    if (dist < 1.0f) return true;

    // Sample along the ray so corners cannot be seen through
    int steps = (int)ceilf(dist / (tileSize * 0.12f));
    if (steps < 1) steps = 1;

    for (int i = 1; i < steps; i++) {
        float t = (float)i / steps;
        GridPos cell = worldToGrid({from.x + dx * t, from.y + dy * t}, tileSize);
        if (maze.at(cell.row, cell.col) == Cell::WALL) return false;
    }
    return true;
}

bool Monster::canDetectPlayer(
    const Maze& maze,
    Vector2 monsterPos,
    MonsterFacing facing,
    Vector2 playerPos,
    bool playerSprinting,
    float tileSize,
    const LevelConfig& cfg,
    bool* outByHearing
) {
    if (outByHearing) *outByHearing = false;

    float dx = playerPos.x - monsterPos.x;
    float dy = playerPos.y - monsterPos.y;
    float dist = dist2D(dx, dy);
    float maxRangePx = cfg.losRangeTiles * tileSize;

    if (dist > maxRangePx) return false;
    if (!checkLineOfSight(maze, monsterPos, playerPos, tileSize, maxRangePx)) return false;
    if (dist < 1.0f) return true;

    // Forward vision cone (~130 deg)
    Vector2 fwd = facingToVec(facing);
    float dot = (dx * fwd.x + dy * fwd.y) / dist;
    float minCos = cosf(cfg.visionHalfAngleDeg * (3.14159265f / 180.0f));
    if (dot >= minCos) return true;

    // Behind/side close-range hearing (bigger if sprinting)
    float hearPx = (playerSprinting ? cfg.closeSenseSprintTiles : cfg.closeSenseWalkTiles) * tileSize;
    if (dist <= hearPx) {
        if (outByHearing) *outByHearing = true;
        return true;
    }
    return false;
}

GridPos Monster::pickSearchTile(const Maze& maze, const LevelConfig& cfg, GridPos playerCell, GridPos monsterCell) const {
    seedMonsterRngOnce();
    vector<GridPos> ring;
    vector<GridPos> fallback;

    int rows = maze.getRows();
    int cols = maze.getCols();

    for (int r = 1; r < rows - 1; r++) {
        for (int c = 1; c < cols - 1; c++) {
            if (!maze.isWalkable(r, c, false)) continue;
            GridPos p = {r, c};
            if (p == playerCell || p == monsterCell) continue;

            float d = dist2D((float)(r - playerCell.row), (float)(c - playerCell.col));
            if (d >= cfg.searchMinRadiusTiles && d <= cfg.searchMaxRadiusTiles) {
                ring.push_back(p);
            } else if (d >= 1.0f && d <= cfg.searchMaxRadiusTiles + 3.0f) {
                fallback.push_back(p);
            }
        }
    }

    if (!ring.empty()) return ring[rand() % ring.size()];
    if (!fallback.empty()) return fallback[rand() % fallback.size()];
    return monsterCell;
}

void Monster::ensurePath(const Maze& maze, GridPos monsterCell, GridPos goalCell) {
    if (path_.empty() || goalCell != lastPathGoal_ || pathIndex_ >= path_.size()) {
        path_ = computeBfsPath(maze, monsterCell, goalCell);
        pathIndex_ = (path_.size() > 1) ? 1 : 0;
        lastPathGoal_ = goalCell;
    }
}

MonsterUpdateEvents Monster::update(
    const Maze& maze,
    const LevelConfig& cfg,
    Vector2 playerPos,
    bool playerSprinting,
    float tileSize,
    const ActiveLure& lure,
    float dt
) {
    MonsterUpdateEvents events{};
    bool lureActive = (lure.active && lure.timer > 0.0f);

    // Capture player on touch unless a lure is distracting the monster
    float distToPlayer = dist2D(playerPos.x - pos_.x, playerPos.y - pos_.y);
    if (!lureActive && distToPlayer <= tileSize * 0.50f) {
        state_ = MonsterState::JUMPSCARE;
        moving_ = false;
        events.capturedPlayer = true;
        return events;
    }

    GridPos monsterCell = worldToGrid(pos_, tileSize);
    GridPos playerCell = worldToGrid(playerPos, tileSize);
    if (!maze.isWalkable(playerCell.row, playerCell.col, false)) playerCell = monsterCell;

    float maxLosPx = cfg.losRangeTiles * tileSize;
    float breakRadiusPx = cfg.chaseBreakRadiusTiles * tileSize;

    bool byHearing = false;
    bool detected = canDetectPlayer(maze, pos_, facing_, playerPos, playerSprinting, tileSize, cfg, &byHearing);
    bool unobstructedLos = checkLineOfSight(maze, pos_, playerPos, tileSize, maxLosPx);
    events.hasLos = detected;
    events.heardSprint = byHearing && playerSprinting;

    MonsterState prevState = state_;
    bool holdAtLure = false;

    // Priority: LURE > CHASE > ALERTED > SEARCHING
    if (lureActive) {
        state_ = MonsterState::LURE;
        targetCell_ = lure.cell;
        if (dist2D(lure.pos.x - pos_.x, lure.pos.y - pos_.y) <= 6.0f) {
            pos_ = lure.pos;
            holdAtLure = true;
            path_.clear();
            pathIndex_ = 0;
            lastPathGoal_ = lure.cell;
        }
    } else if (detected || (prevState == MonsterState::CHASE && (unobstructedLos || distToPlayer <= breakRadiusPx))) {
        if (prevState != MonsterState::CHASE) {
            events.enteredChase = true;
            float pdx = playerPos.x - pos_.x;
            float pdy = playerPos.y - pos_.y;
            if (fabsf(pdx) >= fabsf(pdy)) facing_ = (pdx >= 0.0f) ? MonsterFacing::RIGHT : MonsterFacing::LEFT;
            else facing_ = (pdy >= 0.0f) ? MonsterFacing::DOWN : MonsterFacing::UP;
        }
        state_ = MonsterState::CHASE;
        targetCell_ = playerCell;
    } else if (alertPending_) {
        state_ = MonsterState::ALERTED;
        targetCell_ = alertCell_;
        Vector2 alertPos = gridToCenter(alertCell_, tileSize);
        if (dist2D(alertPos.x - pos_.x, alertPos.y - pos_.y) <= 8.0f) {
            alertPending_ = false;
            hasSearchTarget_ = false;
            state_ = MonsterState::SEARCHING;
        }
    } else {
        state_ = MonsterState::SEARCHING;
    }

    if (state_ == MonsterState::SEARCHING) {
        Vector2 searchPos = gridToCenter(searchCell_, tileSize);
        bool reached = hasSearchTarget_ && (dist2D(searchPos.x - pos_.x, searchPos.y - pos_.y) <= 8.0f);
        float playerDist = dist2D((float)(searchCell_.row - playerCell.row), (float)(searchCell_.col - playerCell.col));
        bool tooFar = hasSearchTarget_ && (playerDist > cfg.searchMaxRadiusTiles + 2.5f);

        if (!hasSearchTarget_ || reached || tooFar || !maze.isWalkable(searchCell_.row, searchCell_.col, false)) {
            searchCell_ = pickSearchTile(maze, cfg, playerCell, monsterCell);
            hasSearchTarget_ = true;
        }
        targetCell_ = searchCell_;
    }

    float speed = cfg.monsterSearchSpeed;
    float frameTime = 0.105f;
    if (state_ == MonsterState::LURE || state_ == MonsterState::ALERTED) {
        speed = cfg.monsterInvestigateSpeed;
        frameTime = 0.082f;
    } else if (state_ == MonsterState::CHASE) {
        speed = cfg.monsterChaseSpeed;
        frameTime = 0.064f;
    }

    if (holdAtLure) {
        moving_ = false;
        animFrame_ = 0;
        animTimer_ = 0.0f;
    } else {
        ensurePath(maze, monsterCell, targetCell_);

        float remaining = speed * dt;
        Vector2 totalDelta = {0.0f, 0.0f};

        while (remaining > 0.0f && pathIndex_ < path_.size()) {
            Vector2 wp = gridToCenter(path_[pathIndex_], tileSize);
            float dx = wp.x - pos_.x;
            float dy = wp.y - pos_.y;
            float dist = dist2D(dx, dy);

            if (dist <= remaining) {
                pos_ = wp;
                totalDelta.x += dx;
                totalDelta.y += dy;
                remaining -= dist;
                pathIndex_++;
            } else {
                float sx = (dx / dist) * remaining;
                float sy = (dy / dist) * remaining;
                pos_.x += sx;
                pos_.y += sy;
                totalDelta.x += sx;
                totalDelta.y += sy;
                remaining = 0.0f;
            }
        }

        moving_ = (dist2D(totalDelta.x, totalDelta.y) > 0.05f);
        if (moving_) {
            if (fabsf(totalDelta.x) >= fabsf(totalDelta.y)) {
                facing_ = (totalDelta.x > 0.0f) ? MonsterFacing::RIGHT : MonsterFacing::LEFT;
            } else {
                facing_ = (totalDelta.y > 0.0f) ? MonsterFacing::DOWN : MonsterFacing::UP;
            }

            animTimer_ += dt;
            if (animTimer_ >= frameTime) {
                animTimer_ -= frameTime;
                animFrame_ = (animFrame_ + 1) % 8;
                if (animFrame_ == 2 || animFrame_ == 6) events.stepped = true;
            }
        } else {
            animFrame_ = 0;
            animTimer_ = 0.0f;
        }
    }

    if (!lureActive && dist2D(playerPos.x - pos_.x, playerPos.y - pos_.y) <= tileSize * 0.50f) {
        state_ = MonsterState::JUMPSCARE;
        moving_ = false;
        events.capturedPlayer = true;
    }

    return events;
}
