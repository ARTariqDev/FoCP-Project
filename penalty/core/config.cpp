#include "../internal.hpp"

using penalty::clampf;

// Difficulty by level. Levels 1-2 are early, 3-5 mid, 6+ late. Everything
// except the beam sizes gets tighter as the level goes up.
PenaltyConfig GetPenaltyConfigForLevel(int level) {
    if (level < 1) level = 1;
    int tier = level - 1;
    if (tier > 6) tier = 6;

    PenaltyConfig cfg = {};
    cfg.level                = level;
    cfg.shiftDuration        = 24.0f + tier * 3.0f;
    cfg.maxConcurrentThreats = (level <= 2) ? 1 : (level <= 5) ? 2 : 3;
    cfg.spawnCooldownMin     = clampf(3.6f - tier * 0.28f, 1.9f, 3.6f);
    cfg.spawnCooldownMax     = clampf(5.0f - tier * 0.34f, 2.9f, 5.0f);
    cfg.breakInDurationMin   = clampf(10.5f - tier * 0.65f, 6.5f, 10.5f);
    cfg.breakInDurationMax   = clampf(13.0f - tier * 0.72f, 8.2f, 13.0f);
    cfg.flashCooldown        = clampf(0.52f - tier * 0.025f, 0.38f, 0.52f);
    cfg.dimBeamRadius        = 270.0f;
    cfg.burstBeamRadius      = 500.0f;
    return cfg;
}
