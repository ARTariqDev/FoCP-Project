#pragma once

// Displays the interactive, sprite-based visual Tutorial & Controls screen inside an
// already-initialized Raylib window. When `startGameMode` is true (triggered on New Game),
// the primary action button reads "BEGIN" and ENTER/SPACE continues directly into Level 1.
// Returns false if the window close button was pressed.
bool RunTutorialScreen(bool startGameMode = false);
