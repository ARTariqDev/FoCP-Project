#pragma once

#include "../maze/maze.hpp"
#include "../maze/levels.hpp"
#include "raylib.h"

#include <vector>

enum class MonsterState {
    SEARCHING = 0,
    ALERTED = 1,
    CHASE = 2,
    LURE = 3,
    JUMPSCARE = 4
};

enum class MonsterFacing {
    DOWN = 0,
    UP = 1,
    RIGHT = 2,
    LEFT = 3
};

struct ActiveLure {
    bool active = false;
    GridPos cell{1, 1};
    Vector2 pos{0.0f, 0.0f};
    float timer = 0.0f;
    float duration = 5.0f;
};

struct MonsterUpdateEvents {
    bool enteredChase = false;
    bool capturedPlayer = false;
    bool stepped = false;
    bool hasLos = false;
    bool heardSprint = false;
};

class Monster {
public:
    void reset(const Maze& maze, float tileSize);

    // Alerts the monster to investigate an exact tile (e.g. a failed chest rhythm challenge).
    // Automatically yields to an active Spacebar LURE per strict state priority.
    void triggerAlert(GridPos cell);

    MonsterUpdateEvents update(
        const Maze& maze,
        const LevelConfig& cfg,
        Vector2 playerPos,
        bool playerSprinting,
        float tileSize,
        const ActiveLure& lure,
        float dt
    );

    Vector2 getPos() const { return pos_; }
    MonsterState getState() const { return state_; }
    MonsterFacing getFacing() const { return facing_; }
    int getAnimFrame() const { return animFrame_; }
    bool isMoving() const { return moving_; }
    bool hasPendingAlert() const { return alertPending_; }
    GridPos getTargetCell() const { return targetCell_; }
    const std::vector<GridPos>& getPath() const { return path_; }
    size_t getPathIndex() const { return pathIndex_; }

    static const char* stateName(MonsterState s);
    static std::vector<GridPos> computeBfsPath(const Maze& maze, GridPos start, GridPos goal);
    static bool checkLineOfSight(const Maze& maze, Vector2 from, Vector2 to, float tileSize, float maxRangePx);
    static bool canDetectPlayer(
        const Maze& maze,
        Vector2 monsterPos,
        MonsterFacing facing,
        Vector2 playerPos,
        bool playerSprinting,
        float tileSize,
        const LevelConfig& cfg,
        bool* outByHearing = nullptr
    );

private:
    Vector2 pos_{0.0f, 0.0f};
    MonsterState state_ = MonsterState::SEARCHING;
    MonsterFacing facing_ = MonsterFacing::DOWN;
    bool moving_ = false;
    int animFrame_ = 0;
    float animTimer_ = 0.0f;

    std::vector<GridPos> path_;
    size_t pathIndex_ = 0;
    GridPos targetCell_{1, 1};
    GridPos lastPathGoal_{-1, -1};

    bool alertPending_ = false;
    GridPos alertCell_{1, 1};

    bool hasSearchTarget_ = false;
    GridPos searchCell_{1, 1};

    GridPos pickSearchTile(const Maze& maze, const LevelConfig& cfg, GridPos playerCell, GridPos monsterCell) const;
    void ensurePath(const Maze& maze, GridPos monsterCell, GridPos goalCell);
};
