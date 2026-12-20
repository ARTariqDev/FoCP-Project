#pragma once

#include <string>
#include <vector>

// Stores collected notes and confession outcomes in data/notes.json.
// Keeping this separate from data/level.json keeps save files simple and readable.
struct NotesSaveData {
    std::vector<std::string> collectedNoteIds;
    std::vector<int> confessedLevels;
    std::vector<int> penaltyRevealedLevels;

    bool hasNote(const std::string& id) const;
    void addNote(const std::string& id);
    void markConfessed(int level);
    void markPenaltyRevealed(int level);
    bool isConfessed(int level) const;
    bool isPenaltyRevealed(int level) const;
};

NotesSaveData LoadNotesSave();
void SaveNotesSave(const NotesSaveData& data);
void ResetNotesSave();
