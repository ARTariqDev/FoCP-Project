#include "maze_section.hpp"
#include "raylib.h"

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Rythm Hell - Maze");
    SetWindowMinSize(640, 480);
    MaximizeWindow();
    SetTargetFPS(60);

    InitAudioDevice();
    RunMazeSection(1);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
