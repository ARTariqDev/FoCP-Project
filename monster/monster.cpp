#include "monster.hpp"

#include <algorithm>
#include <cmath>
#include <queue>
#include <random>

namespace {
std::mt19937& getMonsterRng() {
    static std::random_device rd;
    static std::mt19937 rng(rd());
    return rng;
}

Vector2 gridToCenter(GridPos cell, float tileSize) {
    return {
        (cell.col + 0.5f) * tileSize,
        (cell.row + 0.5f) * tileSize
    };
}

GridPos worldToGrid(Vector2 pos, float tileSize) {
    return {
        static_cast<int>(std::floor(pos.y / tileSize)),
        static_cast<int>(std::floor(pos.x / tileSize))
    };
}

Vector2 facingToUnitVec(MonsterFacing facing) {
    switch (facing) {
        case MonsterFacing::DOWN:  return {0.0f, 1.0f};
        case MonsterFacing::UP:    return {0.0f, -1.0f};
        case MonsterFacing::RIGHT: return {1.0f, 0.0f};
        case MonsterFacing::LEFT:  return {-1.0f, 0.0f};
    }
    return {0.0f, 1.0f};
}
} // namespace

const char* Monster::stateName(MonsterState s) {
    switch (s) {
        case MonsterState::SEARCHING: return "SEARCHING";
        case MonsterState::ALERTED:   return "ALERTED";
        case MonsterState::CHASE:     return "CHASE";
        case MonsterState::LURE:      return "LURE";
        case MonsterState::JUMPSCARE: return "JUMPSCARE";
    }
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

std::vector<GridPos> Monster::computeBfsPath(const Maze& maze, GridPos start, GridPos goal) {
    if (start == goal) {
        return {start};
    }

    int rows = maze.getRows();
    int cols = maze.getCols();
    if (!maze.inBounds(start.row, start.col) || !maze.inBounds(goal.row, goal.col)) {
        return {};
    }

    std::vector<std::vector<bool>> visited(rows, std::vector<bool>(cols, false));
    std::vector<std::vector<GridPos>> parent(rows, std::vector<GridPos>(cols, {-1, -1}));
    std::queue<GridPos> q;

    visited[start.row][start.col] = true;
    q.push(start);

    constexpr int dr[4] = {-1, 1, 0, 0};
    constexpr int dc[4] = {0, 0, -1, 1};

    bool found = false;
    while (!q.empty()) {
        GridPos cur = q.front();
        q.pop();

        if (cur == goal) {
            found = true;
            break;
        }

        for (int i = 0; i < 4; ++i) {
            int nr = cur.row + dr[i];
            int nc = cur.col + dc[i];
            if (!maze.inBounds(nr, nc) || visited[nr][nc]) continue;
            // Monster patrols interior walkable tiles (never walks out through the perimeter EXIT).
            if (!maze.isWalkable(nr, nc, false)) continue;

            visited[nr][nc] = true;
            parent[nr][nc] = cur;
            q.push({nr, nc});
        }
    }

    if (!found) {
        return {};
    }

    std::vector<GridPos> path;
    for (GridPos cur = goal; cur.row != -1; cur = parent[cur.row][cur.col]) {
        path.push_back(cur);
        if (cur == start) break;
    }
    std::reverse(path.begin(), path.end());
    return path;
}

bool Monster::checkLineOfSight(const Maze& maze, Vector2 from, Vector2 to, float tileSize, float maxRangePx) {
    float dx = to.x - from.x;
    float dy = to.y - from.y;
    float dist = std::hypot(dx, dy);
    if (dist > maxRangePx) {
        return false;
    }
    if (dist < 1.0f) {
        return true;
    }

    // Sample finely along the ray so thin wall corners cannot be seen through.
    float stepPx = tileSize * 0.12f;
    int steps = std::max(1, static_cast<int>(std::ceil(dist / stepPx)));
    for (int i = 1; i < steps; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(steps);
        Vector2 p{from.x + dx * t, from.y + dy * t};
        GridPos cell = worldToGrid(p, tileSize);
        if (maze.at(cell.row, cell.col) == Cell::WALL) {
            return false;
        }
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
    float dist = std::hypot(dx, dy);
    float maxRangePx = cfg.losRangeTiles * tileSize;

    if (dist > maxRangePx) {
        return false;
    }
    if (!checkLineOfSight(maze, monsterPos, playerPos, tileSize, maxRangePx)) {
        return false;
    }

    // 1. Forward vision cone (~130 deg) out to full LOS range.
    if (dist < 1.0f) {
        return true;
    }
    Vector2 fwd = facingToUnitVec(facing);
    float dot = (dx * fwd.x + dy * fwd.y) / dist;
    float minCos = std::cos(cfg.visionHalfAngleDeg * (3.14159265f / 180.0f));
    if (dot >= minCos) {
        return true;
    }

    // 2. Behind/beside close-range sense: wider if the player is loudly sprinting.
    float closeSensePx = (playerSprinting ? cfg.closeSenseSprintTiles : cfg.closeSenseWalkTiles) * tileSize;
    if (dist <= closeSensePx) {
        if (outByHearing) *outByHearing = true;
        return true;
    }

    return false;
}

GridPos Monster::pickSearchTile(const Maze& maze, const LevelConfig& cfg, GridPos playerCell, GridPos monsterCell) const {
    auto& rng = getMonsterRng();
    std::vector<GridPos> ringCandidates;
    std::vector<GridPos> fallbackCandidates;

    int rows = maze.getRows();
    int cols = maze.getCols();

    float minR = cfg.searchMinRadiusTiles;
    float maxR = cfg.searchMaxRadiusTiles;

    for (int r = 1; r < rows - 1; ++r) {
        for (int c = 1; c < cols - 1; ++c) {
            if (!maze.isWalkable(r, c, false)) continue;
            GridPos p{r, c};
            if (p == playerCell || p == monsterCell) continue;

            float dPlayer = std::hypot(
                static_cast<float>(r - playerCell.row),
                static_cast<float>(c - playerCell.col)
            );
            // Fair tightening ring around the player (never the player's exact tile).
            if (dPlayer >= minR && dPlayer <= maxR) {
                ringCandidates.push_back(p);
            } else if (dPlayer >= 1.0f && dPlayer <= maxR + 3.0f) {
                fallbackCandidates.push_back(p);
            }
        }
    }

    if (!ringCandidates.empty()) {
        std::uniform_int_distribution<size_t> dist(0, ringCandidates.size() - 1);
        return ringCandidates[dist(rng)];
    }
    if (!fallbackCandidates.empty()) {
        std::uniform_int_distribution<size_t> dist(0, fallbackCandidates.size() - 1);
        return fallbackCandidates[dist(rng)];
    }
    return monsterCell;
}

void Monster::ensurePath(const Maze& maze, GridPos monsterCell, GridPos goalCell) {
    bool needReplan = path_.empty() || (goalCell != lastPathGoal_) || (pathIndex_ >= path_.size());
    if (needReplan) {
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

    // 4. JUMPSCARE (Capture): capture on collision only when no active LURE holds the monster's attention.
    //    While a lure is active, the monster ignores/skips the player and heads straight for the lure.
    float distToPlayer = std::hypot(playerPos.x - pos_.x, playerPos.y - pos_.y);
    if (!lureActive && distToPlayer <= tileSize * 0.50f) {
        state_ = MonsterState::JUMPSCARE;
        moving_ = false;
        events.capturedPlayer = true;
        return events;
    }

    GridPos monsterCell = worldToGrid(pos_, tileSize);
    GridPos playerCell = worldToGrid(playerPos, tileSize);
    // Clamp playerCell to interior if player is stepping onto perimeter exit
    if (!maze.isWalkable(playerCell.row, playerCell.col, false)) {
        playerCell = monsterCell;
    }

    float maxLosPx = cfg.losRangeTiles * tileSize;
    float breakRadiusPx = cfg.chaseBreakRadiusTiles * tileSize;

    bool byHearing = false;
    bool detected = canDetectPlayer(maze, pos_, facing_, playerPos, playerSprinting, tileSize, cfg, &byHearing);
    bool unobstructedLos = checkLineOfSight(maze, pos_, playerPos, tileSize, maxLosPx);
    events.hasLos = detected;
    events.heardSprint = byHearing && playerSprinting;

    MonsterState prevState = state_;
    bool holdAtLure = false;

    // --- Strict Priority State Machine ---
    // Priority 1: LURE (5.0s Sound Active) — overrides CHASE, ALERTED, and player capture.
    if (lureActive) {
        state_ = MonsterState::LURE;
        targetCell_ = lure.cell;
        float distToLure = std::hypot(lure.pos.x - pos_.x, lure.pos.y - pos_.y);
        if (distToLure <= 6.0f) {
            pos_ = lure.pos;
            holdAtLure = true;
            path_.clear();
            pathIndex_ = 0;
            lastPathGoal_ = lure.cell;
        }
    }
    // Priority 2a: LINE OF SIGHT (CHASE):
    //   - Enter chase only when detected (in forward vision cone OR too close / sprinting loudly behind).
    //   - Once chasing, maintain chase until BOTH unobstructed LOS breaks AND player leaves break radius.
    else if (detected || (prevState == MonsterState::CHASE && (unobstructedLos || distToPlayer <= breakRadiusPx))) {
        if (prevState != MonsterState::CHASE) {
            events.enteredChase = true;
            // Immediately turn toward the player when startled from behind or spotting them.
            float pdx = playerPos.x - pos_.x;
            float pdy = playerPos.y - pos_.y;
            if (std::abs(pdx) >= std::abs(pdy)) {
                facing_ = (pdx >= 0.0f) ? MonsterFacing::RIGHT : MonsterFacing::LEFT;
            } else {
                facing_ = (pdy >= 0.0f) ? MonsterFacing::DOWN : MonsterFacing::UP;
            }
        }
        state_ = MonsterState::CHASE;
        targetCell_ = playerCell;
    }
    // Priority 2b: ALERTED (Exact failed chest tile investigation).
    else if (alertPending_) {
        state_ = MonsterState::ALERTED;
        targetCell_ = alertCell_;
        Vector2 alertPos = gridToCenter(alertCell_, tileSize);
        if (std::hypot(alertPos.x - pos_.x, alertPos.y - pos_.y) <= 8.0f) {
            alertPending_ = false;
            hasSearchTarget_ = false;
            state_ = MonsterState::SEARCHING;
        }
    }
    // Priority 3: SEARCHING (Default — prowls a general radius around the player).
    else {
        state_ = MonsterState::SEARCHING;
    }

    if (state_ == MonsterState::SEARCHING) {
        Vector2 searchPos = gridToCenter(searchCell_, tileSize);
        bool reachedSearch = hasSearchTarget_ && (std::hypot(searchPos.x - pos_.x, searchPos.y - pos_.y) <= 8.0f);
        float searchDistFromPlayer = std::hypot(
            static_cast<float>(searchCell_.row - playerCell.row),
            static_cast<float>(searchCell_.col - playerCell.col)
        );
        // Re-pick if reached, invalid, or player moved far beyond the current search ring.
        bool staleSearch = hasSearchTarget_ && (searchDistFromPlayer > cfg.searchMaxRadiusTiles + 2.5f);
        if (!hasSearchTarget_ || reachedSearch || staleSearch || !maze.isWalkable(searchCell_.row, searchCell_.col, false)) {
            searchCell_ = pickSearchTile(maze, cfg, playerCell, monsterCell);
            hasSearchTarget_ = true;
        }
        targetCell_ = searchCell_;
    }

    // Select movement speed and animation cadence by active state.
    float activeSpeed = cfg.monsterSearchSpeed;
    float frameDuration = 0.105f;
    switch (state_) {
        case MonsterState::LURE:
        case MonsterState::ALERTED:
            activeSpeed = cfg.monsterInvestigateSpeed;
            frameDuration = 0.082f;
            break;
        case MonsterState::CHASE:
            activeSpeed = cfg.monsterChaseSpeed;
            frameDuration = 0.064f;
            break;
        case MonsterState::SEARCHING:
        case MonsterState::JUMPSCARE:
            break;
    }

    // Follow BFS path smoothly across tile centers.
    if (holdAtLure) {
        moving_ = false;
        animFrame_ = 0;
        animTimer_ = 0.0f;
    } else {
        ensurePath(maze, monsterCell, targetCell_);

        float remaining = activeSpeed * dt;
        Vector2 totalDelta{0.0f, 0.0f};

        while (remaining > 0.0f && pathIndex_ < path_.size()) {
            Vector2 wp = gridToCenter(path_[pathIndex_], tileSize);
            float dx = wp.x - pos_.x;
            float dy = wp.y - pos_.y;
            float dist = std::hypot(dx, dy);

            if (dist <= remaining) {
                pos_ = wp;
                totalDelta.x += dx;
                totalDelta.y += dy;
                remaining -= dist;
                ++pathIndex_;
            } else {
                float stepX = (dx / dist) * remaining;
                float stepY = (dy / dist) * remaining;
                pos_.x += stepX;
                pos_.y += stepY;
                totalDelta.x += stepX;
                totalDelta.y += stepY;
                remaining = 0.0f;
            }
        }

        float moved = std::hypot(totalDelta.x, totalDelta.y);
        moving_ = (moved > 0.05f);

        if (moving_) {
            if (std::abs(totalDelta.x) >= std::abs(totalDelta.y)) {
                facing_ = (totalDelta.x > 0.0f) ? MonsterFacing::RIGHT : MonsterFacing::LEFT;
            } else {
                facing_ = (totalDelta.y > 0.0f) ? MonsterFacing::DOWN : MonsterFacing::UP;
            }

            animTimer_ += dt;
            if (animTimer_ >= frameDuration) {
                animTimer_ -= frameDuration;
                animFrame_ = (animFrame_ + 1) % 8;
                if (animFrame_ == 2 || animFrame_ == 6) {
                    events.stepped = true;
                }
            }
        } else {
            animFrame_ = 0;
            animTimer_ = 0.0f;
        }
    }

    // Final capture check after movement step (skipped while an active LURE distracts the monster).
    if (!lureActive && std::hypot(playerPos.x - pos_.x, playerPos.y - pos_.y) <= tileSize * 0.50f) {
        state_ = MonsterState::JUMPSCARE;
        moving_ = false;
        events.capturedPlayer = true;
    }

    return events;
}
