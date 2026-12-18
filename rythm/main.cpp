#include "rythm.hpp"
#include "raylib.h"

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Dance Into Hell - Rhythm Ritual");
    SetWindowMinSize(800, 520);
    MaximizeWindow();
    SetTargetFPS(60);

    ChangeDirectory(GetApplicationDirectory());
    InitAudioDevice();

    RunRhythmSection(1, true);

    CloseAudioDevice();
    CloseWindow();
    return 0;
}
