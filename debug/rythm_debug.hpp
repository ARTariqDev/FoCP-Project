#pragma once

#include "raylib.h"

struct RhythmDebugState {
    bool enabled = false;
    bool autoHit = false;
    bool showRadii = true;
};

struct RhythmDebugActions {
    bool instantWin = false;
    bool instantFail = false;
    bool skipTenSec = false;
    int selectedLevel = 0;
};

struct RhythmDebugStats {
    int level = 1;
    int difficultyLevel = 1;
    float timeElapsed = 0.0f;
    float duration = 15.0f;
    int hits = 0;
    int requiredHits = 1;
    int totalNotes = 1;
    int misses = 0;
    int combo = 0;
    int monsterSteps = 0;
    float hitRadiusPx = 0.0f;
    float twoPtRadiusPx = 0.0f;
    float perfectRadiusPx = 0.0f;
    float amazingRadiusPx = 0.0f;
};

// Draws horizontal hit-window lines centered around hitY on the rhythm highway.
void DrawRhythmDebugRadii(float boardX, float boardW, float hitY, Font font,
                          const RhythmDebugStats& stats);

// Draws the compact Ctrl+D debug panel on the top-left of the rhythm screen.
RhythmDebugActions DrawRhythmDebugPanel(RhythmDebugState& dbg, const RhythmDebugStats& stats,
                                        Font font, int screenW, int screenH, Vector2 mouse,
                                        bool allowLevelSelect);
