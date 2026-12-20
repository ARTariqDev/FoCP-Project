#pragma once

#include <string>
#include <vector>

// A single torn paper note found inside a maze chest.
// Levels 1-2 give 3 notes from their single chest; levels 3-10 give 2 notes per chest.
struct LoreNote {
    int level;
    int chestIndex;          // 0-based chest inside that level
    const char* id;          // saved in data/notes.json (e.g. "L1_N1")
    const char* title;       // short heading shown on the paper card
    const char* headerLine;  // small top tag (like "St. Jude Clinic" or "Margin Scratch")
    const char* body;        // full text shown when expanded
};

// One multiple-choice question asked by The Confessor.
struct ConfessorQuestion {
    const char* prompt;
    const char* options[4];
    int correctIndex;
};

// Full confession data for one level (1 to 10).
struct LevelConfession {
    int level;
    const char* chapterTitle;
    const char* introLine;
    const char* outroCorrect;
    const char* revelationSummary; // shown if the player survives the penalty
    int seqQuestionCount;          // 1-2 on normal levels, 5 on Level 10 finale
    ConfessorQuestion seqQuestions[5];
    ConfessorQuestion sinQuestion; // final "CONFESS YOUR SIN" prompt
};

// Lookup helpers (implemented in lore.cpp).
const std::vector<LoreNote>& GetAllLoreNotes();
std::vector<LoreNote> GetNotesForLevel(int level);
std::vector<LoreNote> GetNotesForChest(int level, int chestIndex);
const LoreNote* FindLoreNoteById(const std::string& id);
const LevelConfession& GetLevelConfession(int level);
