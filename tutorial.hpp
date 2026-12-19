#pragma once

// Which section's focused tutorial to show just before the player enters it on a New Game.
enum class TutorialSection {
    MAZE,
    RHYTHM,
    PENALTY
};

// Displays the interactive, sprite-based visual Tutorial & Controls screen inside an
// already-initialized Raylib window. When `startGameMode` is true (triggered on New Game),
// the primary action button reads "BEGIN" and ENTER/SPACE continues directly into Level 1.
// Returns false if the window close button was pressed.
bool RunTutorialScreen(bool startGameMode = false);

// Displays a focused tutorial screen for one section (Maze, Rhythm, or Penalty).
// Used during every New Game right before the player encounters each mechanic.
// Returns false if the window close button was pressed.
bool RunSectionTutorial(TutorialSection section);
