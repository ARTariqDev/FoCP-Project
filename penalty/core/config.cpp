#include "../internal.hpp"

using penalty::clampf;

// Difficulty by level. Starts with 1 monster and adds 1 every two levels,
// capped at 4 (one per passage). Everything except beam sizes tightens too.
PenaltyConfig GetPenaltyConfigForLevel(int level) {
    if (level < 1) level = 1;
    int tier = level - 1;
    if (tier > 6) tier = 6;

    int maxThreats = 1 + (level - 1) / 2;
    if (maxThreats > PENALTY_NUM_ENTRIES) maxThreats = PENALTY_NUM_ENTRIES;

    PenaltyConfig cfg = {};
    cfg.level                = level;
    cfg.shiftDuration        = 24.0f + tier * 3.0f;
    cfg.maxConcurrentThreats = maxThreats;
    cfg.spawnCooldownMin     = clampf(3.6f - tier * 0.28f, 1.9f, 3.6f);
    cfg.spawnCooldownMax     = clampf(5.0f - tier * 0.34f, 2.9f, 5.0f);
    cfg.breakInDurationMin   = clampf(10.5f - tier * 0.65f, 6.5f, 10.5f);
    cfg.breakInDurationMax   = clampf(13.0f - tier * 0.72f, 8.2f, 13.0f);
    cfg.flashCooldown        = clampf(0.52f - tier * 0.025f, 0.38f, 0.52f);
    cfg.dimBeamRadius        = 270.0f;
    cfg.burstBeamRadius      = 500.0f;
    return cfg;
}
