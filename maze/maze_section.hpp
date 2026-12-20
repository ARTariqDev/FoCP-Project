#pragma once

#include <functional>

enum class MazeSessionExit {
    RETURN_TO_MENU,
    EXIT_GAME,
    WINDOW_CLOSED
};

struct MazeCallbacks {
    // Called automatically right after a level is completed (persists progress to data/level.json).
    std::function<void(int completedLevel)> onLevelCompleted;

    // Optional hook called when the player starts the Rhythm Ritual at a chest.
    // chestIndex is zero-based in the order chests are collected.
    std::function<bool(int level, int chestIndex, bool* outWindowClosed)> onChestChallenge;

    // Optional hook called when the player unlocks a CHEST (saves the 2-3 lore papers inside).
    std::function<void(int level, int chestIndex)> onChestOpened;

    // Optional hook called right after the player exits a level (runs Confessor sequence,
    // and Night Watch Penalty + Revelation if they answer wrongly).
    // Returns true to proceed to the next level, false to return to main menu.
    std::function<bool(int level, bool* outWindowClosed)> onConfessorChallenge;

    // Optional hook called when a penalty is triggered (runs Night Watch Penalty).
    // Returns true if survived, false if aborted/exited.
    std::function<bool(int level, bool* outWindowClosed)> onPenaltyChallenge;

    // Optional hook called from the Pause Menu to open the visual Tutorial screen.
    // Returns false if the window close button was pressed.
    std::function<bool()> onOpenTutorial;
};

// Runs the Maze exploration stage starting at `startLevel` inside an already-initialized
// Raylib window & audio device. Loads and unloads its own assets cleanly.
MazeSessionExit RunMazeSection(int startLevel = 1, const MazeCallbacks& callbacks = {});
