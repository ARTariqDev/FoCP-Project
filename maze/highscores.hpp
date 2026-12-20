#pragma once

#include "json.hpp"
#include "levels.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <vector>

// Stores fastest completion times (in seconds) in data/highscores.json.
// High scores ALWAYS persist, even when the player starts a New Game.
// `overallBestTime` is the sum of all 10 level best times (0 until all 10 are cleared).
struct HighScoreData {
    float levelBestTimes[MAX_LEVELS]{};
    float overallBestTime = 0.0f;
};

inline const char* HIGHSCORES_FILE = "data/highscores.json";

inline double roundTwoDecimals(float value) {
    return std::round(static_cast<double>(value) * 100.0) / 100.0;
}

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
    std::error_code ec;
    std::filesystem::create_directories("data", ec);

    std::ofstream outFile(HIGHSCORES_FILE, std::ios::trunc);
    if (!outFile.is_open()) return;

    std::vector<double> times(MAX_LEVELS, 0.0);
    for (int i = 0; i < MAX_LEVELS; i++) {
        times[i] = roundTwoDecimals(data.levelBestTimes[i]);
    }

    nlohmann::json j = {
        {"overall_best_time", roundTwoDecimals(data.overallBestTime)},
        {"level_best_times", times}
    };
    outFile << j.dump(2) << "\n";
}

inline HighScoreData LoadHighScores() {
    HighScoreData data;
    std::ifstream inFile(HIGHSCORES_FILE);
    if (!inFile.is_open()) {
        SaveHighScores(data);
        return data;
    }

    nlohmann::json j = nlohmann::json::parse(inFile, nullptr, false);
    if (j.is_discarded() || !j.is_object()) {
        return data;
    }

    auto times = j.value("level_best_times", std::vector<float>{});
    for (int i = 0; i < MAX_LEVELS && i < static_cast<int>(times.size()); i++) {
        data.levelBestTimes[i] = times[i] > 0.0f ? times[i] : 0.0f;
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
