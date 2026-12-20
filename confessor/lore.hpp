#pragma once

#include <string>
#include <vector>

// A single torn paper note found inside a maze chest (loaded from data/lore.json).
struct LoreNote {
    int level = 1;
    int chestIndex = 0;      // 0-based chest inside that level
    std::string id;          // saved in data/notes.json (e.g. "L1_N1")
    std::string title;       // short heading shown on the paper card
    std::string headerLine;  // small top tag (like "Sunday" or "Margin")
    std::string body;        // full text shown when expanded
};

// One multiple-choice question asked by The Confessor.
struct ConfessorQuestion {
    std::string prompt;
    std::string options[4];
    int correctIndex = 0;
};

// Full confession data for one level (1 to 10).
struct LevelConfession {
    int level = 1;
    std::string chapterTitle;
    std::string introLine;
    std::string outroCorrect;
    std::string revelationSummary;
    int seqQuestionCount = 0;      // 1-2 on normal levels, 5 on Level 10 finale
    ConfessorQuestion seqQuestions[5];
    ConfessorQuestion sinQuestion; // final "CONFESS YOUR SIN" prompt
};

// Lookup helpers (implemented in lore.cpp).
const std::vector<LoreNote>& GetAllLoreNotes();
std::vector<LoreNote> GetNotesForLevel(int level);
std::vector<LoreNote> GetNotesForChest(int level, int chestIndex);
const LoreNote* FindLoreNoteById(const std::string& id);
const LevelConfession& GetLevelConfession(int level);
