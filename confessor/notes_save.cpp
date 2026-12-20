#include "notes_save.hpp"
#include "json.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>

using namespace std;
using json = nlohmann::json;

static const char* NOTES_FILE = "data/notes.json";

bool NotesSaveData::hasNote(const string& id) const {
    return find(collectedNoteIds.begin(), collectedNoteIds.end(), id) != collectedNoteIds.end();
}

void NotesSaveData::addNote(const string& id) {
    if (!id.empty() && !hasNote(id)) {
        collectedNoteIds.push_back(id);
    }
}

void NotesSaveData::markConfessed(int level) {
    if (!isConfessed(level)) {
        confessedLevels.push_back(level);
        sort(confessedLevels.begin(), confessedLevels.end());
    }
}

void NotesSaveData::markPenaltyRevealed(int level) {
    if (!isPenaltyRevealed(level)) {
        penaltyRevealedLevels.push_back(level);
        sort(penaltyRevealedLevels.begin(), penaltyRevealedLevels.end());
    }
}

bool NotesSaveData::isConfessed(int level) const {
    return find(confessedLevels.begin(), confessedLevels.end(), level) != confessedLevels.end();
}

bool NotesSaveData::isPenaltyRevealed(int level) const {
    return find(penaltyRevealedLevels.begin(), penaltyRevealedLevels.end(), level) != penaltyRevealedLevels.end();
}

NotesSaveData LoadNotesSave() {
    NotesSaveData data;
    ifstream inFile(NOTES_FILE);
    if (!inFile.is_open()) {
        SaveNotesSave(data);
        return data;
    }

    json j = json::parse(inFile, nullptr, false);
    if (j.is_discarded() || !j.is_object()) {
        return data;
    }

    data.collectedNoteIds = j.value("collected_notes", vector<string>{});
    data.confessedLevels = j.value("confessed_levels", vector<int>{});
    data.penaltyRevealedLevels = j.value("penalty_revealed_levels", vector<int>{});
    return data;
}

void SaveNotesSave(const NotesSaveData& data) {
    std::error_code ec;
    std::filesystem::create_directories("data", ec);

    ofstream outFile(NOTES_FILE, ios::trunc);
    if (!outFile.is_open()) return;

    json j = {
        {"collected_notes", data.collectedNoteIds},
        {"confessed_levels", data.confessedLevels},
        {"penalty_revealed_levels", data.penaltyRevealedLevels}
    };
    outFile << j.dump(2) << "\n";
}

void ResetNotesSave() {
    NotesSaveData empty;
    SaveNotesSave(empty);
}
