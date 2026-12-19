#pragma once

#include "notes_save.hpp"

enum class ConfessorOutcome {
    PASSED,              // Player answered all questions and confessed the sin correctly
    FAILED_NEED_PENALTY, // Player answered wrongly -> launch Night Watch Penalty
    WINDOW_CLOSED        // Player closed the window
};

// Opening confrontation shown on every New Game (skippable with TAB or ESC).
// Introduces purgatory, asks "Can you recall your sins?", and casts the player
// into the dungeon to discover their past.
// Returns false only if the window close button was pressed.
bool RunConfessorPrologue();

// Runs the first-person FNAF 6 audio-log style Confessor sequence for `level`.
// Uses the already-initialized Raylib window and audio device.
// Collected notes in `notesData` appear as clickable papers on the wooden table.
ConfessorOutcome RunConfessorSection(int level, const NotesSaveData& notesData);

// Shown after surviving the Night Watch Penalty.
// Reveals the correct lore sequence and the sin the player had to confess to.
// Returns false if the window close button was pressed.
bool RunRevelationScreen(int level, const NotesSaveData& notesData);
