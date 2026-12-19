#pragma once

#include "levels.hpp"

#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

// Stores fastest completion times (in seconds) in highscores.json.
// High scores ALWAYS persist, even when the player starts a New Game.
// `overallBestTime` is the sum of all 10 level best times (0 until all 10 are cleared).
struct HighScoreData {
    float levelBestTimes[MAX_LEVELS]{};
    float overallBestTime = 0.0f;
};

inline const char* HIGHSCORES_FILE = "highscores.json";

inline void RecomputeOverallBest(HighScoreData& data) {
    float sum = 0.0f;
    for (int i = 0; i < MAX_LEVELS; i++) {
        if (data.levelBestTimes[i] <= 0.0f) {
            data.overallBestTime = 0.0f;
            return;
        }
        sum += data.levelBestTimes[i];
    }
    data.overallBestTime = sum;
}

inline void SaveHighScores(const HighScoreData& data) {
    std::ofstream outFile(HIGHSCORES_FILE, std::ios::trunc);
    if (!outFile.is_open()) return;

    outFile << std::fixed << std::setprecision(2);
    outFile << "{\n";
    outFile << "  \"overall_best_time\": " << data.overallBestTime << ",\n";
    outFile << "  \"level_best_times\": [";
    for (int i = 0; i < MAX_LEVELS; i++) {
        if (i > 0) outFile << ", ";
        outFile << data.levelBestTimes[i];
    }
    outFile << "]\n";
    outFile << "}\n";
    outFile.close();
}

inline HighScoreData LoadHighScores() {
    HighScoreData data;
    std::ifstream inFile(HIGHSCORES_FILE);
    if (!inFile.is_open()) {
        SaveHighScores(data);
        return data;
    }

    std::ostringstream ss;
    ss << inFile.rdbuf();
    std::string text = ss.str();
    inFile.close();

    // Parse "level_best_times": [12.34, 0.00, ...]
    size_t keyPos = text.find("\"level_best_times\"");
    if (keyPos != std::string::npos) {
        size_t start = text.find('[', keyPos);
        size_t end = text.find(']', start);
        if (start != std::string::npos && end != std::string::npos) {
            int idx = 0;
            size_t i = start + 1;
            while (i < end && idx < MAX_LEVELS) {
                while (i < end && !(std::isdigit((unsigned char)text[i]) || text[i] == '.')) i++;
                if (i >= end) break;
                size_t numEnd = i;
                while (numEnd < end && (std::isdigit((unsigned char)text[numEnd]) || text[numEnd] == '.')) {
                    numEnd++;
                }
                float val = std::stof(text.substr(i, numEnd - i));
                data.levelBestTimes[idx] = val > 0.0f ? val : 0.0f;
                idx++;
                i = numEnd;
            }
        }
    }

    RecomputeOverallBest(data);
    return data;
}

// Records a completed level time. Returns true if it is a new personal best.
inline bool RecordLevelTime(HighScoreData& data, int level, float elapsedSec) {
    if (level < 1 || level > MAX_LEVELS || elapsedSec <= 0.0f) return false;

    int idx = level - 1;
    bool isNewBest = (data.levelBestTimes[idx] <= 0.0f || elapsedSec < data.levelBestTimes[idx]);
    if (isNewBest) {
        data.levelBestTimes[idx] = elapsedSec;
    }
    RecomputeOverallBest(data);
    SaveHighScores(data);
    return isNewBest;
}

// Helper to sum all completed levels so far (handy for display).
inline float SumCompletedBestTimes(const HighScoreData& data, int* outClearedCount = nullptr) {
    float sum = 0.0f;
    int cleared = 0;
    for (int i = 0; i < MAX_LEVELS; i++) {
        if (data.levelBestTimes[i] > 0.0f) {
            sum += data.levelBestTimes[i];
            cleared++;
        }
    }
    if (outClearedCount) *outClearedCount = cleared;
    return sum;
}
