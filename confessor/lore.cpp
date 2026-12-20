#include "lore.hpp"
#include "json.hpp"

#include <fstream>

using json = nlohmann::json;
using std::string;
using std::vector;

namespace {

ConfessorQuestion parseQuestion(const json& j) {
    ConfessorQuestion q;
    q.prompt = j.value("prompt", "Missing prompt");
    q.correctIndex = j.value("correct_index", 0);
    if (j.contains("options") && j["options"].is_array()) {
        for (int i = 0; i < 4 && i < static_cast<int>(j["options"].size()); i++) {
            q.options[i] = j["options"][i].get<string>();
        }
    }
    return q;
}

struct LoreDatabase {
    vector<LoreNote> notes;
    vector<LevelConfession> confessions;
};

const LoreDatabase& getDatabase() {
    static LoreDatabase db;
    static bool loaded = false;
    if (loaded) return db;
    loaded = true;

    // Safe fallback confessions in case data/lore.json is missing
    db.confessions.resize(10);
    for (int i = 0; i < 10; i++) {
        db.confessions[i].level = i + 1;
        db.confessions[i].chapterTitle = "CHAPTER " + std::to_string(i + 1);
    }

    std::ifstream in("data/lore.json");
    if (!in.is_open()) in.open("../data/lore.json");
    if (!in.is_open()) return db;

    json j = json::parse(in, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return db;

    if (j.contains("notes") && j["notes"].is_array()) {
        for (const auto& item : j["notes"]) {
            LoreNote n;
            n.level = item.value("level", 1);
            n.chestIndex = item.value("chest_index", 0);
            n.id = item.value("id", "");
            n.title = item.value("title", "");
            n.headerLine = item.value("header_line", "");
            n.body = item.value("body", "");
            db.notes.push_back(n);
        }
    }

    if (j.contains("confessions") && j["confessions"].is_array()) {
        for (const auto& item : j["confessions"]) {
            int lvl = item.value("level", 0);
            if (lvl < 1 || lvl > 10) continue;
            LevelConfession& c = db.confessions[lvl - 1];
            c.level = lvl;
            c.chapterTitle = item.value("chapter_title", c.chapterTitle);
            c.introLine = item.value("intro_line", "");
            c.outroCorrect = item.value("outro_correct", "");
            c.revelationSummary = item.value("revelation_summary", "");

            c.seqQuestionCount = 0;
            if (item.contains("seq_questions") && item["seq_questions"].is_array()) {
                for (const auto& q : item["seq_questions"]) {
                    if (c.seqQuestionCount >= 5) break;
                    c.seqQuestions[c.seqQuestionCount++] = parseQuestion(q);
                }
            }
            if (item.contains("sin_question") && item["sin_question"].is_object()) {
                c.sinQuestion = parseQuestion(item["sin_question"]);
            }
        }
    }
    return db;
}

} // namespace

const vector<LoreNote>& GetAllLoreNotes() {
    return getDatabase().notes;
}

vector<LoreNote> GetNotesForLevel(int level) {
    vector<LoreNote> list;
    for (const LoreNote& note : getDatabase().notes) {
        if (note.level == level) list.push_back(note);
    }
    return list;
}

vector<LoreNote> GetNotesForChest(int level, int chestIndex) {
    vector<LoreNote> list;
    for (const LoreNote& note : getDatabase().notes) {
        if (note.level == level && note.chestIndex == chestIndex) {
            list.push_back(note);
        }
    }
    return list;
}

const LoreNote* FindLoreNoteById(const string& id) {
    for (const LoreNote& note : getDatabase().notes) {
        if (id == note.id) return &note;
    }
    return nullptr;
}

const LevelConfession& GetLevelConfession(int level) {
    if (level < 1) level = 1;
    if (level > 10) level = 10;
    return getDatabase().confessions[level - 1];
}
