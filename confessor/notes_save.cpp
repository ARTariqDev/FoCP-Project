#include "notes_save.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

using namespace std;

static const char* NOTES_FILE = "notes.json";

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

// Reads a JSON array of quoted strings like: "collected_notes": ["L1_N1", "L1_N2"]
static vector<string> parseStringArray(const string& text, const string& key) {
    vector<string> result;
    size_t keyPos = text.find("\"" + key + "\"");
    if (keyPos == string::npos) return result;

    size_t start = text.find('[', keyPos);
    size_t end = text.find(']', start);
    if (start == string::npos || end == string::npos) return result;

    size_t i = start + 1;
    while (i < end) {
        size_t q1 = text.find('"', i);
        if (q1 == string::npos || q1 >= end) break;
        size_t q2 = text.find('"', q1 + 1);
        if (q2 == string::npos || q2 >= end) break;
        result.push_back(text.substr(q1 + 1, q2 - q1 - 1));
        i = q2 + 1;
    }
    return result;
}

// Reads a JSON array of integers like: "confessed_levels": [1, 2]
static vector<int> parseIntArray(const string& text, const string& key) {
    vector<int> result;
    size_t keyPos = text.find("\"" + key + "\"");
    if (keyPos == string::npos) return result;

    size_t start = text.find('[', keyPos);
    size_t end = text.find(']', start);
    if (start == string::npos || end == string::npos) return result;

    size_t i = start + 1;
    while (i < end) {
        while (i < end && !isdigit((unsigned char)text[i])) i++;
        if (i >= end) break;
        int val = 0;
        while (i < end && isdigit((unsigned char)text[i])) {
            val = val * 10 + (text[i] - '0');
            i++;
        }
        result.push_back(val);
    }
    return result;
}

NotesSaveData LoadNotesSave() {
    NotesSaveData data;
    ifstream inFile(NOTES_FILE);
    if (!inFile.is_open()) {
        SaveNotesSave(data);
        return data;
    }

    ostringstream ss;
    ss << inFile.rdbuf();
    string text = ss.str();
    inFile.close();

    data.collectedNoteIds = parseStringArray(text, "collected_notes");
    data.confessedLevels = parseIntArray(text, "confessed_levels");
    data.penaltyRevealedLevels = parseIntArray(text, "penalty_revealed_levels");
    return data;
}

void SaveNotesSave(const NotesSaveData& data) {
    ofstream outFile(NOTES_FILE, ios::trunc);
    if (!outFile.is_open()) return;

    outFile << "{\n";
    outFile << "  \"collected_notes\": [";
    for (size_t i = 0; i < data.collectedNoteIds.size(); i++) {
        if (i > 0) outFile << ", ";
        outFile << "\"" << data.collectedNoteIds[i] << "\"";
    }
    outFile << "],\n";

    outFile << "  \"confessed_levels\": [";
    for (size_t i = 0; i < data.confessedLevels.size(); i++) {
        if (i > 0) outFile << ", ";
        outFile << data.confessedLevels[i];
    }
    outFile << "],\n";

    outFile << "  \"penalty_revealed_levels\": [";
    for (size_t i = 0; i < data.penaltyRevealedLevels.size(); i++) {
        if (i > 0) outFile << ", ";
        outFile << data.penaltyRevealedLevels[i];
    }
    outFile << "]\n";
    outFile << "}\n";
    outFile.close();
}

void ResetNotesSave() {
    NotesSaveData empty;
    SaveNotesSave(empty);
}
