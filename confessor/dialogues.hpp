#pragma once

#include "json.hpp"

#include <fstream>
#include <string>
#include <vector>

// Loads Confessor dialogue lines from data/dialogues.json using nlohmann/json.
struct LevelDialogue {
    std::string arrival;
    std::string intro;
    std::string revelationLine;
    std::string passOutro;
    std::string failOutro;
};

struct ConfessorDialogues {
    std::vector<std::string> prologueLines;
    std::vector<std::string> prologueReplies;
    std::string verdictIntro = "The verdict is...";
    std::string verdictTrue = "TRUE";
    std::string verdictFalse = "FALSE";
    std::string verdictFinalTrue = "RELEASED";
    std::string verdictFinalFalse = "DENIED";
    std::string deskHintLevel1 = "Inspect the torn pages placed before you.";
    std::string revelationIntro = "You endured the dark. Now hear what you refused to say.";
    LevelDialogue levels[10];
};

inline ConfessorDialogues LoadConfessorDialogues() {
    ConfessorDialogues d;

    // Safe fallback values in case data/dialogues.json is missing or invalid
    d.prologueLines = {
        "Be still. The tape has already begun.",
        "You stand in the quiet between life and whatever waits beneath.",
        "Once, your hands knew the weight of a violin. Little else remains.",
        "Can you recall your sins?",
        "Of course not, poor soul. Memory always dims before it returns.",
        "Descend, then. Gather the pages left inside the locked chests. I will be waiting."
    };
    d.prologueReplies = {"\"I... don't remember.\"", "\"What are you?\""};
    for (int i = 0; i < 10; i++) {
        d.levels[i] = {
            "You returned from the corridors below.",
            "Set the pages in order and speak.",
            "The record does not lie, even when memory tries to hide it.",
            "Proceed to the next floor.",
            "Spend the night in the dark until your memory sharpens."
        };
    }

    std::ifstream in("data/dialogues.json");
    if (!in.is_open()) in.open("../data/dialogues.json");
    if (!in.is_open()) return d;

    nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return d;

    auto pLines = j.value("prologue_lines", std::vector<std::string>{});
    if (pLines.size() >= 6) d.prologueLines = pLines;
    auto pReplies = j.value("prologue_replies", std::vector<std::string>{});
    if (pReplies.size() >= 2) d.prologueReplies = pReplies;

    d.verdictIntro = j.value("verdict_intro", d.verdictIntro);
    d.verdictTrue = j.value("verdict_true", d.verdictTrue);
    d.verdictFalse = j.value("verdict_false", d.verdictFalse);
    d.verdictFinalTrue = j.value("verdict_final_true", d.verdictFinalTrue);
    d.verdictFinalFalse = j.value("verdict_final_false", d.verdictFinalFalse);
    d.deskHintLevel1 = j.value("desk_hint_level1", d.deskHintLevel1);
    d.revelationIntro = j.value("revelation_intro", d.revelationIntro);

    if (j.contains("levels") && j["levels"].is_array()) {
        for (const auto& item : j["levels"]) {
            int lvl = item.value("level", 0);
            if (lvl < 1 || lvl > 10) continue;
            LevelDialogue& out = d.levels[lvl - 1];
            out.arrival = item.value("arrival", out.arrival);
            out.intro = item.value("intro", out.intro);
            out.revelationLine = item.value("revelation_line", out.revelationLine);
            out.passOutro = item.value("pass_outro", out.passOutro);
            out.failOutro = item.value("fail_outro", out.failOutro);
        }
    }

    return d;
}
