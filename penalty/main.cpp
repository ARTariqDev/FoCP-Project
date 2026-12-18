#include "raylib.h"
#include "penalty.hpp"

// ============================================================================
// Rythm Hell — Dungeon Night Watch Penalty Standalone Launcher (`make run penalty`)
// ============================================================================

enum DemoScreen {
    DEMO_MENU = 0,
    DEMO_NIGHT_WATCH
};

static void DrawMenu(const PenaltyAssets* assets, int selectedLevel, int lastClearedLevel, int sw, int sh) {
    ClearBackground(Color{ 10, 10, 14, 255 });

    // Subtle darkened pixel-art dungeon cell backdrop on the menu
    if (assets != nullptr && assets->hasViewTexture[VIEW_CELL]) {
        Texture2D bg = assets->viewTextures[VIEW_CELL];
        Rectangle src = { 0, 0, (float)bg.width, (float)bg.height };
        Rectangle dst = { 0, 0, (float)sw, (float)sh };
        DrawTexturePro(bg, src, dst, Vector2{ 0, 0 }, 0.0f, Color{ 95, 92, 100, 255 });
    }
    DrawRectangle(0, 0, sw, sh, Color{ 8, 8, 12, 155 });
    DrawRectangleLinesEx(Rectangle{ 26, 26, (float)sw - 52, (float)sh - 52 }, 2.0f, Color{ 115, 48, 50, 210 });

    const char* title    = "RYTHM HELL";
    const char* subtitle = "DUNGEON NIGHT WATCH PENALTY  -  FIRST-PERSON SURVIVAL";
    DrawText(title,    (sw - MeasureText(title, 56)) / 2,    68, 56, Color{ 230, 56, 56, 255 });
    DrawText(subtitle, (sw - MeasureText(subtitle, 21)) / 2, 134, 21, Color{ 230, 218, 200, 255 });

    if (lastClearedLevel > 0) {
        const char* cleared = TextFormat("6:00 AM Survived on Level %d! Ready for Level %d.",
                                         lastClearedLevel, lastClearedLevel + 1);
        DrawText(cleared, (sw - MeasureText(cleared, 20)) / 2, 174, 20, Color{ 170, 240, 185, 255 });
    }

    // Preview scaling card
    PenaltyConfig cfg = GetPenaltyConfigForLevel(selectedLevel);
    const char* tier = (selectedLevel <= 2) ? "EARLY TIER"
                     : (selectedLevel <= 4) ? "MID TIER" : "LATE TIER";

    Rectangle card = { (float)(sw - 680) * 0.5f, 216.0f, 680.0f, 265.0f };
    DrawRectangleRec(card, Color{ 14, 14, 20, 225 });
    DrawRectangleLinesEx(card, 2.0f, Color{ 125, 78, 72, 220 });

    const char* lvlTxt = TextFormat("<  SELECT NIGHT LEVEL: %d  (%s)  >", selectedLevel, tier);
    DrawText(lvlTxt, (sw - MeasureText(lvlTxt, 24)) / 2, (int)card.y + 22, 24, Color{ 255, 232, 172, 255 });

    DrawText(TextFormat("Shift Length (12AM - 6AM) :  %.0f seconds", cfg.shiftDuration),
             (int)card.x + 52, (int)card.y + 72, 18, Color{ 222, 218, 218, 255 });
    DrawText(TextFormat("Max Simultaneous Faces    :  %d across 4 dungeon passages", cfg.maxConcurrentThreats),
             (int)card.x + 52, (int)card.y + 102, 18, Color{ 222, 218, 218, 255 });
    DrawText(TextFormat("Break-In Timer Window     :  %.1fs - %.1fs", cfg.breakInDurationMin, cfg.breakInDurationMax),
             (int)card.x + 52, (int)card.y + 132, 18, Color{ 222, 218, 218, 255 });
    DrawText(TextFormat("Spawn Cooldown            :  %.1fs - %.1fs", cfg.spawnCooldownMin, cfg.spawnCooldownMax),
             (int)card.x + 52, (int)card.y + 162, 18, Color{ 222, 218, 218, 255 });
    DrawText(TextFormat("Burst-Flash Recharge      :  %.2fs  (Wide Beam)", cfg.flashCooldown),
             (int)card.x + 52, (int)card.y + 192, 18, Color{ 222, 218, 218, 255 });

    const char* tip = "Listen for stone footsteps, rattling chains, shifting bones & breathing!";
    DrawText(tip, (sw - MeasureText(tip, 15)) / 2, (int)card.y + 230, 15, Color{ 230, 182, 122, 235 });

    const char* startTxt = "[ENTER / SPACE / CLICK]  BEGIN DUNGEON WATCH";
    DrawText(startTxt, (sw - MeasureText(startTxt, 26)) / 2, 520, 26, Color{ 255, 242, 195, 255 });

    const char* c1 = "LEFT/RIGHT (or 1-6): Select Level   |   A/W/D/S or Click Passages: Check Corridors, Grate & Alcove";
    const char* c2 = "MOUSE: Aim Wide Flashlight   |   LEFT CLICK / SPACE: Burst-Flash   |   F1: Debug   |   ESC: Quit";
    DrawText(c1, (sw - MeasureText(c1, 16)) / 2, 588, 16, Color{ 185, 182, 190, 225 });
    DrawText(c2, (sw - MeasureText(c2, 16)) / 2, 616, 16, Color{ 185, 182, 190, 225 });
}

int main() {
    const int screenWidth  = 1280;
    const int screenHeight = 720;

    InitWindow(screenWidth, screenHeight, "Rythm Hell - Dungeon Night Watch Penalty");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    InitAudioDevice();

    PenaltyAssets assets = {};
    LoadPenaltyAssets(&assets);

    PenaltyState penalty = {};
    InitPenalty(&penalty, 1, screenWidth, screenHeight);

    DemoScreen screen     = DEMO_MENU;
    int selectedLevel     = 1;
    int lastClearedLevel  = 0;
    bool quitRequested    = false;

    while (!WindowShouldClose() && !quitRequested) {
        float dt = GetFrameTime();

        if (screen == DEMO_MENU) {
            if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
                selectedLevel = (selectedLevel > 1) ? (selectedLevel - 1) : 6;
            }
            if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
                selectedLevel = (selectedLevel < 6) ? (selectedLevel + 1) : 1;
            }
            for (int k = 1; k <= 6; ++k) {
                if (IsKeyPressed(KEY_ZERO + k)) selectedLevel = k;
            }

            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                penalty.attemptCount = 0;
                ResetPenalty(&penalty, selectedLevel);
                screen = DEMO_NIGHT_WATCH;
            } else if (IsKeyPressed(KEY_ESCAPE)) {
                quitRequested = true;
            }
        } else {
            PenaltyOutcome outcome = UpdatePenalty(&penalty, &assets, dt);
            if (outcome == PENALTY_SURVIVED) {
                lastClearedLevel = selectedLevel;
                if (selectedLevel < 6) selectedLevel++;
                screen = DEMO_MENU;
            } else if (outcome == PENALTY_EXIT_TO_MENU) {
                screen = DEMO_MENU;
            }
        }

        // Offscreen RenderTexture2D light mask must render BEFORE BeginDrawing()
        if (screen == DEMO_NIGHT_WATCH) {
            RenderPenaltyLightMask(&penalty);
        }

        BeginDrawing();
        if (screen == DEMO_MENU) {
            DrawMenu(&assets, selectedLevel, lastClearedLevel, screenWidth, screenHeight);
        } else {
            DrawPenalty(&penalty, &assets);
        }
        EndDrawing();
    }

    CleanupPenalty(&penalty);
    UnloadPenaltyAssets(&assets);
    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }
    CloseWindow();
    return 0;
}
