#pragma once

enum class RhythmOutcome {
    WIN,
    FAIL,
    ABORTED_TO_MENU,
    WINDOW_CLOSED
};

// Runs the requested rhythm difficulty inside an initialized Raylib window and audio device.
// Loads and unloads its own assets without closing the shared window or audio device.
RhythmOutcome RunRhythmSection(int level = 1, bool showTitleScreen = true);
