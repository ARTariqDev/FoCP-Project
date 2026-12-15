#include "maze/levels.hpp"
#include "maze/maze_section.hpp"
#include "penalty/penalty.hpp"
#include "rythm/rythm.hpp"
#include "tutorial.hpp"
#include "ui_fonts.hpp"
#include "raylib.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>

namespace {

constexpr const char* SAVE_FILE_PATH = "level.json";

struct SaveProgress {
    int lastCompletedLevel = 0; // 0 means no level completed yet
};

void WriteSaveFile(int lastCompletedLevel) {
    int clamped = std::clamp(lastCompletedLevel, 0, MAX_LEVELS);
    std::ofstream out(SAVE_FILE_PATH, std::ios::trunc);
    if (!out.is_open()) {
        TraceLog(LOG_WARNING, "Failed to write %s", SAVE_FILE_PATH);
        return;
    }
    out << "{\n"
        << "  \"last_completed_level\": " << clamped << "\n"
        << "}\n";
}

SaveProgress ReadSaveFile() {
    SaveProgress progress{};
    std::ifstream in(SAVE_FILE_PATH);
    if (!in.is_open()) {
        WriteSaveFile(0);
        return progress;
    }

    std::ostringstream ss;
    ss << in.rdbuf();
    std::string content = ss.str();

    const std::string key = "\"last_completed_level\"";
    size_t keyPos = content.find(key);
    if (keyPos == std::string::npos) return progress;

    size_t colonPos = content.find(':', keyPos + key.size());
    if (colonPos == std::string::npos) return progress;

    size_t i = colonPos + 1;
    while (i < content.size() && std::isspace(static_cast<unsigned char>(content[i]))) ++i;

    int value = 0;
    bool foundDigits = false;
    while (i < content.size() && std::isdigit(static_cast<unsigned char>(content[i]))) {
        value = value * 10 + (content[i] - '0');
        foundDigits = true;
        ++i;
    }

    if (foundDigits) {
        progress.lastCompletedLevel = std::clamp(value, 0, MAX_LEVELS);
    }
    return progress;
}

void ResetSaveFile() {
    WriteSaveFile(0);
}

std::string ResolvePath(const char* path) {
    if (FileExists(path)) return path;
    std::string parent = std::string("../") + path;
    if (FileExists(parent.c_str())) return parent;
    return "";
}

Texture2D LoadTexIfExists(const char* path, int filter = TEXTURE_FILTER_BILINEAR) {
    std::string resolved = ResolvePath(path);
    if (resolved.empty()) return Texture2D{};
    Texture2D tex = LoadTexture(resolved.c_str());
    if (tex.id > 0) SetTextureFilter(tex, filter);
    return tex;
}

Sound LoadSfxIfExists(const char* path) {
    std::string resolved = ResolvePath(path);
    if (resolved.empty()) return Sound{};
    return LoadSound(resolved.c_str());
}

void DrawTextCentered(Font font, const char* text, float cx, float y, float fontSize, Color tint, float spacing = 1.5f) {
    Vector2 sz = MeasureTextEx(font, text, fontSize, spacing);
    DrawTextEx(font, text, {cx - sz.x * 0.5f, y}, fontSize, spacing, tint);
}

// Runs the Night Watch Penalty section inside the shared Raylib window & audio device.
bool RunPenaltySection(int level, bool* outWindowClosed) {
    if (outWindowClosed) *outWindowClosed = false;

    int viewW = std::max(640, GetRenderWidth());
    int viewH = std::max(480, GetRenderHeight());

    PenaltyAssets assets{};
    LoadPenaltyAssets(&assets);

    PenaltyState penalty{};
    int penaltyLevel = std::clamp(level, 1, 6);
    InitPenalty(&penalty, penaltyLevel, viewW, viewH);
    penalty.attemptCount = 0;
    ResetPenalty(&penalty, penaltyLevel);

    bool survived = false;
    bool finished = false;

    while (!WindowShouldClose() && !finished) {
        int curW = GetRenderWidth();
        int curH = GetRenderHeight();
        if (curW > 0 && curH > 0 && (curW != penalty.screenWidth || curH != penalty.screenHeight)) {
            if (penalty.lightMaskLoaded) {
                UnloadRenderTexture(penalty.lightMask);
            }
            penalty.screenWidth = curW;
            penalty.screenHeight = curH;
            penalty.lightMask = LoadRenderTexture(curW, curH);
            penalty.lightMaskLoaded = (penalty.lightMask.id != 0);
        }

        float dt = std::min(GetFrameTime(), 0.05f);
        PenaltyOutcome outcome = UpdatePenalty(&penalty, &assets, dt);
        if (outcome == PENALTY_SURVIVED) {
            survived = true;
            finished = true;
        } else if (outcome == PENALTY_EXIT_TO_MENU) {
            survived = false;
            finished = true;
        }

        RenderPenaltyLightMask(&penalty);

        BeginDrawing();
        DrawPenalty(&penalty, &assets);
        EndDrawing();
    }

    if (WindowShouldClose() && outWindowClosed) {
        *outWindowClosed = true;
    }

    CleanupPenalty(&penalty);
    UnloadPenaltyAssets(&assets);
    return survived;
}

} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Rythm Hell");
    SetWindowMinSize(800, 520);
    MaximizeWindow();
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    InitAudioDevice();

    SaveProgress save = ReadSaveFile();

    // Clean, non-pixel serif & sans fonts + realistic translucent blood splash overlay.
    CleanFont serifFont = LoadCleanSerifFont(144);
    CleanFont sansFont  = LoadCleanSansFont(44);
    Texture2D bloodSplashTex = LoadTexIfExists("assets/title_blood_splash.png", TEXTURE_FILTER_BILINEAR);

    Music menuAmbience{};
    std::string ambPath = ResolvePath("assets/sfx/ambience.wav");
    if (!ambPath.empty()) {
        menuAmbience = LoadMusicStream(ambPath.c_str());
        menuAmbience.looping = true;
        SetMusicVolume(menuAmbience, 0.32f);
        PlayMusicStream(menuAmbience);
    }

    Sound clickSfx  = LoadSfxIfExists("assets/sfx/chest_open.wav");
    if (clickSfx.frameCount > 0) SetSoundVolume(clickSfx, 0.45f);
    Sound deniedSfx = LoadSfxIfExists("assets/sfx/door_locked.wav");
    if (deniedSfx.frameCount > 0) SetSoundVolume(deniedSfx, 0.55f);

    // Unified callbacks connecting Maze -> Rhythm -> Penalty + Tutorial + level.json auto-save.
    MazeCallbacks gameCallbacks{};
    gameCallbacks.onLevelCompleted = [&](int completedLevel) {
        save.lastCompletedLevel = std::clamp(completedLevel, 1, MAX_LEVELS);
        WriteSaveFile(save.lastCompletedLevel);
    };
    gameCallbacks.onChestChallenge = [&](int level, bool* outWindowClosed) -> bool {
        RhythmOutcome outcome = RunRhythmSection(level, false);
        if (outcome == RhythmOutcome::WINDOW_CLOSED) {
            if (outWindowClosed) *outWindowClosed = true;
            return false;
        }
        return outcome == RhythmOutcome::WIN;
    };
    gameCallbacks.onPenaltyChallenge = [&](int level, bool* outWindowClosed) -> bool {
        return RunPenaltySection(level, outWindowClosed);
    };
    gameCallbacks.onOpenTutorial = [&]() -> bool {
        return RunTutorialScreen();
    };

    constexpr int MENU_COUNT = 4; // 0=NEW GAME, 1=LOAD GAME, 2=TUTORIAL, 3=EXIT
    int selectedIndex = 0;
    std::string statusNotice;
    float statusNoticeTimer = 0.0f;
    bool quitApp = false;

    auto launchGame = [&](int startLevel) {
        if (menuAmbience.stream.buffer != nullptr) {
            PauseMusicStream(menuAmbience);
        }

        MazeSessionExit exitReason = RunMazeSection(startLevel, gameCallbacks);
        save = ReadSaveFile();

        if (exitReason == MazeSessionExit::WINDOW_CLOSED || exitReason == MazeSessionExit::EXIT_GAME) {
            quitApp = true;
        } else if (menuAmbience.stream.buffer != nullptr) {
            ResumeMusicStream(menuAmbience);
        }
    };

    while (!WindowShouldClose() && !quitApp) {
        float dt = std::min(GetFrameTime(), 0.05f);
        if (menuAmbience.stream.buffer != nullptr) {
            UpdateMusicStream(menuAmbience);
        }
        if (statusNoticeTimer > 0.0f) {
            statusNoticeTimer = std::max(0.0f, statusNoticeTimer - dt);
        }

        int viewW = GetRenderWidth();
        int viewH = GetRenderHeight();
        float uiScale = std::max(0.82f, static_cast<float>(viewH) / 860.0f);

        Vector2 mousePos = GetMousePosition();
        if (GetScreenWidth() > 0 && GetScreenHeight() > 0) {
            mousePos.x *= static_cast<float>(viewW) / static_cast<float>(GetScreenWidth());
            mousePos.y *= static_cast<float>(viewH) / static_cast<float>(GetScreenHeight());
        }

        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
            selectedIndex = (selectedIndex + MENU_COUNT - 1) % MENU_COUNT;
        }
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
            selectedIndex = (selectedIndex + 1) % MENU_COUNT;
        }
        if (IsKeyPressed(KEY_ESCAPE)) {
            quitApp = true;
            continue;
        }

        // Menu geometry (stark, centered under the title).
        float titleSize = std::min(static_cast<float>(viewW) * 0.095f, 112.0f * uiScale);
        float titleY = viewH * 0.25f;

        float itemW = 340.0f * uiScale;
        float itemH = 58.0f * uiScale;
        float itemGap = 8.0f * uiScale;
        float menuTopY = viewH * 0.54f;

        std::array<Rectangle, MENU_COUNT> itemRects{};
        int hoveredIndex = -1;
        for (int i = 0; i < MENU_COUNT; ++i) {
            itemRects[i] = {
                (static_cast<float>(viewW) - itemW) * 0.5f,
                menuTopY + i * (itemH + itemGap),
                itemW,
                itemH
            };
            if (CheckCollisionPointRec(mousePos, itemRects[i])) {
                hoveredIndex = i;
                selectedIndex = i;
            }
        }

        int triggered = -1;
        if (hoveredIndex >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            triggered = hoveredIndex;
        } else if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            triggered = selectedIndex;
        }

        if (triggered == 0) {
            // NEW GAME: reset level.json, display the visual tutorial first, then start Level 1.
            if (clickSfx.frameCount > 0) PlaySound(clickSfx);
            ResetSaveFile();
            save.lastCompletedLevel = 0;
            if (!RunTutorialScreen(true)) {
                quitApp = true;
                continue;
            }
            launchGame(1);
            continue;
        } else if (triggered == 1) {
            // LOAD GAME: automatically load the most recently completed level from level.json.
            save = ReadSaveFile();
            if (save.lastCompletedLevel >= 1) {
                if (clickSfx.frameCount > 0) PlaySound(clickSfx);
                launchGame(save.lastCompletedLevel);
                continue;
            } else {
                if (deniedSfx.frameCount > 0) PlaySound(deniedSfx);
                statusNotice = "No saved level in level.json yet — start a New Game first.";
                statusNoticeTimer = 3.0f;
            }
        } else if (triggered == 2) {
            // TUTORIAL: launch visual sprite-based tutorial screen.
            if (!RunTutorialScreen()) {
                quitApp = true;
            }
            continue;
        } else if (triggered == 3) {
            // EXIT: cleanly quit the game.
            quitApp = true;
            continue;
        }

        // =====================================================================
        // RENDER: Pure Pitch-Black Background + Crisp White Title + Blood Splash
        // =====================================================================
        BeginDrawing();
        ClearBackground(BLACK);

        // Front & center crisp non-pixel white title.
        const char* titleText = "RYTHM HELL";
        Vector2 titleSz = MeasureTextEx(serifFont.font, titleText, titleSize, 4.0f);
        float titleX = (static_cast<float>(viewW) - titleSz.x) * 0.5f;
        DrawTextEx(serifFont.font, titleText, {titleX, titleY}, titleSize, 4.0f, Color{246, 246, 248, 255});

        // Translucent organic crimson blood splash layered directly over the white letters.
        if (bloodSplashTex.id > 0) {
            float splashW = titleSz.x * 1.18f;
            float splashH = splashW * (static_cast<float>(bloodSplashTex.height) / static_cast<float>(bloodSplashTex.width));
            Rectangle sSrc{0, 0, static_cast<float>(bloodSplashTex.width), static_cast<float>(bloodSplashTex.height)};
            Rectangle sDst{
                static_cast<float>(viewW) * 0.5f - splashW * 0.5f,
                titleY + titleSz.y * 0.52f - splashH * 0.46f,
                splashW,
                splashH
            };
            DrawTexturePro(bloodSplashTex, sSrc, sDst, {0, 0}, 0.0f, WHITE);
        }

        // Minimalist monochrome menu options (NO red boxes!).
        const std::array<const char*, MENU_COUNT> labels = {
            "NEW GAME",
            "LOAD GAME",
            "TUTORIAL",
            "EXIT"
        };

        float itemFontSize = 26.0f * uiScale;
        float subFontSize  = 13.5f * uiScale;

        for (int i = 0; i < MENU_COUNT; ++i) {
            bool sel = (selectedIndex == i);
            bool isDisabledLoad = (i == 1 && save.lastCompletedLevel <= 0);

            Color textCol = sel
                ? (isDisabledLoad ? Color{175, 175, 185, 255} : WHITE)
                : (isDisabledLoad ? Color{95, 95, 105, 255} : Color{155, 155, 165, 255});

            Vector2 m = MeasureTextEx(sansFont.font, labels[i], itemFontSize, 2.0f);
            float tx = (static_cast<float>(viewW) - m.x) * 0.5f;
            float ty = itemRects[i].y + (i == 1 ? 6.0f * uiScale : (itemRects[i].height - m.y) * 0.5f);

            DrawTextEx(sansFont.font, labels[i], {tx, ty}, itemFontSize, 2.0f, textCol);

            // Subtle progress indicator right beneath LOAD GAME.
            if (i == 1) {
                const char* sub = (save.lastCompletedLevel >= 1)
                    ? TextFormat("Level %d", save.lastCompletedLevel)
                    : "No Save";
                DrawTextCentered(
                    sansFont.font, sub, static_cast<float>(viewW) * 0.5f,
                    ty + m.y + 2.0f * uiScale, subFontSize,
                    save.lastCompletedLevel >= 1 ? Color{185, 185, 195, 215} : Color{95, 95, 105, 185},
                    1.0f
                );
            }

            // Clean understated white underline + tiny blood-drop dot for active selection.
            if (sel) {
                float underlineY = (i == 1) ? (ty + m.y + 20.0f * uiScale) : (ty + m.y + 5.0f * uiScale);
                DrawLineEx(
                    {tx - 12.0f * uiScale, underlineY},
                    {tx + m.x + 12.0f * uiScale, underlineY},
                    1.5f * uiScale,
                    Color{230, 230, 236, 220}
                );
                DrawCircle(
                    static_cast<int>(tx - 24.0f * uiScale),
                    static_cast<int>(ty + m.y * 0.5f),
                    3.8f * uiScale,
                    Color{165, 18, 24, 240}
                );
            }
        }

        // Subtle status notice if clicking Load Game with no save.
        if (statusNoticeTimer > 0.0f && !statusNotice.empty()) {
            float fade = std::min(1.0f, statusNoticeTimer / 0.6f);
            DrawTextCentered(
                sansFont.font, statusNotice.c_str(), static_cast<float>(viewW) * 0.5f,
                menuTopY + MENU_COUNT * (itemH + itemGap) + 18.0f * uiScale,
                15.0f * uiScale,
                Color{195, 195, 205, static_cast<unsigned char>(235 * fade)},
                0.8f
            );
        }

        EndDrawing();
    }

    if (bloodSplashTex.id > 0) UnloadTexture(bloodSplashTex);
    serifFont.unload();
    sansFont.unload();
    if (menuAmbience.stream.buffer != nullptr) {
        StopMusicStream(menuAmbience);
        UnloadMusicStream(menuAmbience);
    }
    if (clickSfx.frameCount > 0) UnloadSound(clickSfx);
    if (deniedSfx.frameCount > 0) UnloadSound(deniedSfx);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
