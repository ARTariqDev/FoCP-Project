#pragma once

#include "../penalty/penalty.hpp"

struct PenaltyDebugActions {
    bool instantSurvive = false;
    bool triggerJumpscare = false;
    bool forceSpawn = false;
    bool toggleFreeze = false;
};

// Draws the unified Ctrl+D (or F1) debug panel for the Night Watch Penalty.
PenaltyDebugActions DrawPenaltyDebugPanel(const PenaltyState& s, const PenaltyAssets* a,
                                          bool freezeShift, Vector2 mouse);
