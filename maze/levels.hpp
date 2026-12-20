#pragma once

#include "json.hpp"

#include <array>
#include <fstream>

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

inline LevelConfig makeFallbackLevelConfig(int level) {
    LevelConfig cfg;
    cfg.level = level;
    cfg.rows = 13 + 2 * level;
    cfg.cols = 19 + 2 * level;
    cfg.chestCount = (level + 1) / 2;
    cfg.lureCount = 3 + (level - 1) / 2;
    cfg.timeLimitSec = 65.0f + (level - 1) * 18.0f + cfg.chestCount * 12.0f;
    cfg.monsterSearchSpeed = 75.0f + (level - 1) * 5.0f;
    cfg.monsterInvestigateSpeed = 100.0f + (level - 1) * 5.0f;
    cfg.monsterChaseSpeed = 135.0f + (level - 1) * 7.0f;
    cfg.losRangeTiles = 7.5f + (level - 1) * 0.25f;
    cfg.chaseBreakRadiusTiles = 5.5f + (level - 1) * 0.22f;
    cfg.searchMaxRadiusTiles = static_cast<float>(13 - level);
    int minR = (11 - level) / 2;
    cfg.searchMinRadiusTiles = static_cast<float>(minR < 1 ? 1 : minR);
    return cfg;
}

// Loads all 10 maze level configs from data/levels.json once (with formula fallbacks).
inline const LevelConfig& getLevelConfig(int level) {
    static std::array<LevelConfig, MAX_LEVELS> configs;
    static bool loaded = false;

    if (!loaded) {
        loaded = true;
        for (int i = 0; i < MAX_LEVELS; i++) {
            configs[i] = makeFallbackLevelConfig(i + 1);
        }

        std::ifstream in("data/levels.json");
        if (!in.is_open()) in.open("../data/levels.json");
        if (in.is_open()) {
            nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
            if (!j.is_discarded() && j.contains("levels") && j["levels"].is_array()) {
                for (const auto& item : j["levels"]) {
                    int lvl = item.value("level", 0);
                    if (lvl < 1 || lvl > MAX_LEVELS) continue;
                    LevelConfig& c = configs[lvl - 1];
                    c.rows = item.value("rows", c.rows);
                    c.cols = item.value("cols", c.cols);
                    c.chestCount = item.value("chest_count", c.chestCount);
                    c.lureCount = item.value("lure_count", c.lureCount);
                    c.timeLimitSec = item.value("time_limit_sec", c.timeLimitSec);
                    c.monsterSearchSpeed = item.value("monster_search_speed", c.monsterSearchSpeed);
                    c.monsterInvestigateSpeed = item.value("monster_investigate_speed", c.monsterInvestigateSpeed);
                    c.monsterChaseSpeed = item.value("monster_chase_speed", c.monsterChaseSpeed);
                    c.losRangeTiles = item.value("los_range_tiles", c.losRangeTiles);
                    c.visionHalfAngleDeg = item.value("vision_half_angle_deg", c.visionHalfAngleDeg);
                    c.closeSenseWalkTiles = item.value("close_sense_walk_tiles", c.closeSenseWalkTiles);
                    c.closeSenseSprintTiles = item.value("close_sense_sprint_tiles", c.closeSenseSprintTiles);
                    c.chaseBreakRadiusTiles = item.value("chase_break_radius_tiles", c.chaseBreakRadiusTiles);
                    c.searchMinRadiusTiles = item.value("search_min_radius_tiles", c.searchMinRadiusTiles);
                    c.searchMaxRadiusTiles = item.value("search_max_radius_tiles", c.searchMaxRadiusTiles);
                }
            }
        }
    }

    if (level < 1) level = 1;
    if (level > MAX_LEVELS) level = MAX_LEVELS;
    return configs[level - 1];
}

inline int getRhythmLevelForChest(int chestCount, int chestIndex) {
    if (chestCount <= 1) return 2;
    if (chestIndex < 0) chestIndex = 0;
    if (chestIndex >= chestCount) chestIndex = chestCount - 1;
    if (chestIndex < 4) return chestIndex + 1;
    return 3 + ((chestIndex - 4) % 2);
}
