#include "../maze_section.hpp"
#include "../levels.hpp"
#include "../../rythm/rythm.hpp"
#include "raylib.h"

const int STANDALONE_WIDTH = 1280;
const int STANDALONE_HEIGHT = 720;
const int STANDALONE_MIN_WIDTH = 640;
const int STANDALONE_MIN_HEIGHT = 480;
const int STANDALONE_FPS = 60;
const int STANDALONE_START_LEVEL = 1;
const char* const STANDALONE_TITLE = "Rythm Hell - Maze";

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(STANDALONE_WIDTH, STANDALONE_HEIGHT, STANDALONE_TITLE);
    SetWindowMinSize(STANDALONE_MIN_WIDTH, STANDALONE_MIN_HEIGHT);
    MaximizeWindow();
    SetTargetFPS(STANDALONE_FPS);

    InitAudioDevice();
    MazeCallbacks callbacks{};
    callbacks.onChestChallenge = [](int mazeLevel, int chestIndex, bool* windowClosed) {
        const int rhythmLevel = getRhythmLevelForChest(
            getLevelConfig(mazeLevel).chestCount, chestIndex);
        const RhythmOutcome outcome = RunRhythmSection(rhythmLevel, false);
        if (outcome == RhythmOutcome::WINDOW_CLOSED) {
            if (windowClosed) *windowClosed = true;
            return false;
        }
        return outcome == RhythmOutcome::WIN;
    };
    RunMazeSection(STANDALONE_START_LEVEL, callbacks);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
