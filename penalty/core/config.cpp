#include "../internal.hpp"

using namespace penalty;

// Difficulty by level. Values come from penalty/constants/constants.hpp.
PenaltyConfig GetPenaltyConfigForLevel(int level) {
    if (level < 1) level = 1;
    int tier = level - 1;
    if (tier > MAX_DIFFICULTY_TIER) tier = MAX_DIFFICULTY_TIER;

    int maxThreats = 1 + (level - 1) / LEVELS_PER_EXTRA_MONSTER;
    if (maxThreats > PENALTY_NUM_ENTRIES) maxThreats = PENALTY_NUM_ENTRIES;

    PenaltyConfig cfg = {};
    cfg.level                = level;
    cfg.shiftDuration        = SHIFT_BASE_SEC + tier * SHIFT_ADD_PER_TIER;
    cfg.maxConcurrentThreats = maxThreats;
    cfg.spawnCooldownMin     = clampf(SPAWN_CD_MIN_BASE - tier * SPAWN_CD_MIN_STEP, SPAWN_CD_MIN_FLOOR, SPAWN_CD_MIN_BASE);
    cfg.spawnCooldownMax     = clampf(SPAWN_CD_MAX_BASE - tier * SPAWN_CD_MAX_STEP, SPAWN_CD_MAX_FLOOR, SPAWN_CD_MAX_BASE);
    cfg.breakInDurationMin   = clampf(BREAKIN_MIN_BASE  - tier * BREAKIN_MIN_STEP,  BREAKIN_MIN_FLOOR,  BREAKIN_MIN_BASE);
    cfg.breakInDurationMax   = clampf(BREAKIN_MAX_BASE  - tier * BREAKIN_MAX_STEP,  BREAKIN_MAX_FLOOR,  BREAKIN_MAX_BASE);
    cfg.flashCooldown        = clampf(FLASH_CD_BASE     - tier * FLASH_CD_STEP,     FLASH_CD_FLOOR,     FLASH_CD_BASE);
    cfg.dimBeamRadius        = DIM_BEAM_RADIUS;
    cfg.burstBeamRadius      = BURST_BEAM_RADIUS;
    return cfg;
}
