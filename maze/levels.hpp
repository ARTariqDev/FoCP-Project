#pragma once

const int MAX_LEVELS = 10;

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

inline LevelConfig getLevelConfig(int level) {
    if (level < 1) level = 1;
    if (level > MAX_LEVELS) level = MAX_LEVELS;

    LevelConfig cfg;
    cfg.level = level;

    // Maze grows +2 rows and +2 cols each level (15x21 -> 33x39)
    cfg.rows = 13 + 2 * level;
    cfg.cols = 19 + 2 * level;

    // Chests: 1, 1, 2, 2, 3, 3, 4, 4, 5, 5
    cfg.chestCount = (level + 1) / 2;

    // Lures: 3 up to 7
    cfg.lureCount = 3 + (level - 1) / 2;

    cfg.timeLimitSec = 65.0f + (level - 1) * 18.0f + cfg.chestCount * 12.0f;

    // Monster speeds (player walk = 180, sprint = 297)
    cfg.monsterSearchSpeed = 75.0f + (level - 1) * 5.0f;
    cfg.monsterInvestigateSpeed = 100.0f + (level - 1) * 5.0f;
    cfg.monsterChaseSpeed = 135.0f + (level - 1) * 7.0f;

    cfg.losRangeTiles = 7.5f + (level - 1) * 0.25f;
    cfg.visionHalfAngleDeg = 65.0f;
    cfg.closeSenseWalkTiles = 2.5f;
    cfg.closeSenseSprintTiles = 4.2f;
    cfg.chaseBreakRadiusTiles = 5.5f + (level - 1) * 0.22f;

    // Search ring gets smaller every level so the monster gets closer
    cfg.searchMaxRadiusTiles = (float)(13 - level);
    int minR = (11 - level) / 2;
    cfg.searchMinRadiusTiles = (float)(minR < 1 ? 1 : minR);

    return cfg;
}

inline int getRhythmLevelForChest(int chestCount, int chestIndex) {
    if (chestCount <= 1) return 2;
    if (chestIndex < 0) chestIndex = 0;
    if (chestIndex >= chestCount) chestIndex = chestCount - 1;
    if (chestIndex < 4) return chestIndex + 1;
    return 3 + ((chestIndex - 4) % 2);
}
