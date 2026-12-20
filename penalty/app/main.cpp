#include "raylib.h"
#include "../internal.hpp"

// Standalone launcher for the penalty section (make run penalty).
// In the full game this screen is skipped, the main menu starts it directly.

using penalty::drawCenteredText;
using penalty::drawUiText;
using penalty::WIN_WIDTH;
using penalty::WIN_HEIGHT;
using penalty::TARGET_FPS;
using penalty::STANDALONE_MAX_LEVEL;

namespace {

enum Screen { MENU, PLAYING };

void drawMenu(const PenaltyAssets& assets, int level, int cleared) {
    ClearBackground(Color{ 10, 10, 14, 255 });

    if (assets.hasViewTexture[VIEW_CELL]) {
        Texture2D bg = assets.viewTextures[VIEW_CELL];
        DrawTexturePro(bg, Rectangle{ 0, 0, (float)bg.width, (float)bg.height },
                       Rectangle{ 0, 0, (float)WIN_WIDTH, (float)WIN_HEIGHT }, Vector2{ 0, 0 }, 0.0f, Color{ 95, 92, 100, 255 });
    }
    DrawRectangle(0, 0, WIN_WIDTH, WIN_HEIGHT, Color{ 8, 8, 12, 155 });

    drawCenteredText(&assets, "RYTHM HELL", 62.0f, 64.0f, Color{ 230, 56, 56, 255 }, true);
    drawCenteredText(&assets, "DUNGEON NIGHT WATCH PENALTY", 136.0f, 24.0f, Color{ 230, 218, 200, 255 });
    if (cleared > 0) {
        drawCenteredText(&assets, TextFormat("Survived level %d. On to level %d.", cleared, cleared + 1),
                         174.0f, 22.0f, Color{ 170, 240, 185, 255 });
    }

    // preview of what this level will be like
    PenaltyConfig cfg = GetPenaltyConfigForLevel(level);
    const char* tier = (level <= 2) ? "EARLY" : (level <= 4) ? "MID" : "LATE";
    Rectangle card = { (WIN_WIDTH - 680) / 2.0f, 216.0f, 680.0f, 250.0f };
    DrawRectangleRec(card, Color{ 14, 14, 20, 225 });
    DrawRectangleLinesEx(card, 2.0f, Color{ 125, 78, 72, 220 });

    drawCenteredText(&assets, TextFormat("<  LEVEL %d  (%s)  >", level, tier),
                     card.y + 22.0f, 26.0f, Color{ 255, 232, 172, 255 });

    float x = card.x + 52.0f;
    float y = card.y + 72.0f;
    Color text = { 222, 218, 218, 255 };
    drawUiText(&assets, TextFormat("Shift length      :  %.0f seconds", cfg.shiftDuration), x, y, 20.0f, text);
    drawUiText(&assets, TextFormat("Faces at once     :  %d", cfg.maxConcurrentThreats), x, y + 30.0f, 20.0f, text);
    drawUiText(&assets, TextFormat("Time to react     :  %.1fs - %.1fs", cfg.breakInDurationMin, cfg.breakInDurationMax), x, y + 60.0f, 20.0f, text);
    drawUiText(&assets, TextFormat("Spawn cooldown    :  %.1fs - %.1fs", cfg.spawnCooldownMin, cfg.spawnCooldownMax), x, y + 90.0f, 20.0f, text);
    drawUiText(&assets, TextFormat("Flash recharge    :  %.2fs", cfg.flashCooldown), x, y + 120.0f, 20.0f, text);

    drawCenteredText(&assets, "[ENTER / SPACE / CLICK]  BEGIN", 510.0f, 28.0f, Color{ 255, 242, 195, 255 });
    drawCenteredText(&assets, "LEFT / RIGHT or 1-8: pick level   |   A W D S: look around   |   CLICK / SPACE: flash",
                     580.0f, 18.0f, Color{ 185, 182, 190, 225 });
    drawCenteredText(&assets, "F1: debug   |   ESC: quit", 608.0f, 18.0f, Color{ 185, 182, 190, 225 });
}

}

int main() {
    InitWindow(WIN_WIDTH, WIN_HEIGHT, "Rythm Hell - Night Watch Penalty");
    SetExitKey(KEY_NULL);
    SetTargetFPS(TARGET_FPS);
    InitAudioDevice();

    PenaltyAssets assets = {};
    LoadPenaltyAssets(&assets);
    PenaltyState penalty = {};
    InitPenalty(&penalty, 1, WIN_WIDTH, WIN_HEIGHT);

    Screen screen = MENU;
    int level = 1;
    int cleared = 0;
    bool quit = false;

    while (!WindowShouldClose() && !quit) {
        if (screen == MENU) {
            if (IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A)) level = (level > 1) ? level - 1 : STANDALONE_MAX_LEVEL;
            if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) level = (level < STANDALONE_MAX_LEVEL) ? level + 1 : 1;
            for (int k = 1; k <= STANDALONE_MAX_LEVEL; k++) {
                if (IsKeyPressed(KEY_ZERO + k)) level = k;
            }

            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                penalty.attemptCount = 0;
                ResetPenalty(&penalty, level);
                screen = PLAYING;
            } else if (IsKeyPressed(KEY_ESCAPE)) {
                quit = true;
            }
        } else {
            PenaltyOutcome result = UpdatePenalty(&penalty, &assets, GetFrameTime());
            if (result == PENALTY_SURVIVED) {
                cleared = level;
                if (level < STANDALONE_MAX_LEVEL) level++;
                screen = MENU;
            } else if (result == PENALTY_EXIT_TO_MENU) {
                screen = MENU;
            }
        }

        if (screen == PLAYING) RenderPenaltyLightMask(&penalty);

        BeginDrawing();
        if (screen == MENU) drawMenu(assets, level, cleared);
        else                DrawPenalty(&penalty, &assets);
        EndDrawing();
    }

    CleanupPenalty(&penalty);
    UnloadPenaltyAssets(&assets);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
