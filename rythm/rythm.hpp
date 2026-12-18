#pragma once

enum class RhythmOutcome {
    WIN,
    FAIL,
    ABORTED_TO_MENU,
    WINDOW_CLOSED
};

// Runs the Rhythm Ritual section inside an already-initialized Raylib window & audio device.
// Loads and unloads its own assets cleanly without closing the shared window or audio device.
RhythmOutcome RunRhythmSection(int level = 1, bool showTitleScreen = true);
