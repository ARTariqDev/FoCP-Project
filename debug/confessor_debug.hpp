#pragma once

#include "raylib.h"

struct ConfessorDebugState {
    bool enabled = false;
    bool highlightCorrect = false;
    bool unlockAllNotes = false;
};

struct ConfessorDebugActions {
    bool pickCorrect = false;
    bool instantPass = false;
    bool triggerPenalty = false;
};

// Draws the compact Ctrl+D debug panel on the top-left of the Confessor screen.
ConfessorDebugActions DrawConfessorDebugPanel(ConfessorDebugState& dbg, int level,
                                              const char* phaseName, int questionNum,
                                              int totalQuestions, bool isSinPrompt,
                                              int correctOptionIndex, Font font,
                                              int screenH, Vector2 mouse);
