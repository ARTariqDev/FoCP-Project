#pragma once

#include <algorithm>

struct LevelConfig {
    int level = 1;
    int rows = 15;
    int cols = 21;
    int chestCount = 0;
    int lureCount = 3;
    float timeLimitSec = 65.0f;

    float monsterSearchSpeed = 75.0f;
    float monsterInvestigateSpeed = 100.0f;
    float monsterChaseSpeed = 135.0f;
    float losRangeTiles = 7.5f;
    float visionHalfAngleDeg = 65.0f;
    float closeSenseWalkTiles = 2.5f;
    float closeSenseSprintTiles = 4.2f;
    float chaseBreakRadiusTiles = 5.5f;
    float searchMinRadiusTiles = 5.0f;
    float searchMaxRadiusTiles = 12.0f;
};

constexpr int MAX_LEVELS = 10;

inline LevelConfig getLevelConfig(int level) {
    int lvl = std::clamp(level, 1, MAX_LEVELS);
    LevelConfig cfg;
    cfg.level = lvl;

    // Odd dimensions growing +2 rows and +2 cols each level (15x21 on L1 -> 33x39 on L10).
    cfg.rows = 13 + 2 * lvl;
    cfg.cols = 19 + 2 * lvl;

    // Chest curve: level / 2 across 10 levels -> 0, 1, 1, 2, 2, 3, 3, 4, 4, 5.
    cfg.chestCount = lvl / 2;

    // Lures scale from 3 (L1-L2) up to 7 (L9-L10).
    cfg.lureCount = 3 + (lvl - 1) / 2;

    // Countdown timer scales with maze size and required chests (65s on L1 -> ~287s on L10).
    cfg.timeLimitSec = 65.0f + static_cast<float>(lvl - 1) * 18.0f + static_cast<float>(cfg.chestCount) * 12.0f;

    // Monster speeds ramp gently across all 10 levels (player walk=180, sprint=297):
    //   Search:      75  -> 120 px/s (slow ominous stalking)
    //   Investigate: 100 -> 145 px/s (LURE / ALERTED)
    //   Chase:       135 -> 198 px/s (tense pursuit, eclipses walk speed in late levels)
    cfg.monsterSearchSpeed = 75.0f + static_cast<float>(lvl - 1) * 5.0f;
    cfg.monsterInvestigateSpeed = 100.0f + static_cast<float>(lvl - 1) * 5.0f;
    cfg.monsterChaseSpeed = 135.0f + static_cast<float>(lvl - 1) * 7.0f;

    cfg.losRangeTiles = 7.5f + static_cast<float>(lvl - 1) * 0.25f;
    cfg.visionHalfAngleDeg = 65.0f;          // 130-degree forward vision cone
    cfg.closeSenseWalkTiles = 2.5f;          // Behind/beside close-sense radius while walking
    cfg.closeSenseSprintTiles = 4.2f;        // Expanded hearing radius when player sprints
    cfg.chaseBreakRadiusTiles = 5.5f + static_cast<float>(lvl - 1) * 0.22f;

    // BFS search ring tightens every level so the stalker zeroes in closer as mazes grow:
    //   Level 1: 5..12 tiles  ->  Level 5: 3..8 tiles  ->  Level 10: 1..3 tiles (never exact tile 0)
    cfg.searchMaxRadiusTiles = static_cast<float>(13 - lvl);
    cfg.searchMinRadiusTiles = static_cast<float>(std::max(1, (11 - lvl) / 2));
    return cfg;
}
