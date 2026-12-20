#include "confessor/confessor.hpp"
#include "confessor/lore.hpp"
#include "confessor/notes_save.hpp"
#include "maze/highscores.hpp"
#include "maze/levels.hpp"
#include "maze/maze_section.hpp"
#include "penalty/penalty.hpp"
#include "rythm/rythm.hpp"
#include "tutorial.hpp"
#include "ui_fonts.hpp"
#include "raylib.h"

#include <cctype>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>

using namespace std;

// Easy-to-edit menu settings
const char* SAVE_FILE = "level.json";
const char* GAME_TITLE = "RYTHM HELL";
const int MENU_COUNT = 4; // 0 = New Game, 1 = Load Game, 2 = Tutorial, 3 = Exit
const char* MENU_LABELS[MENU_COUNT] = {"NEW GAME", "LOAD GAME", "TUTORIAL", "EXIT"};

const int WIN_W = 1280;
const int WIN_H = 720;
const int TARGET_FPS = 60;
const float AMBIENCE_VOL = 0.32f;
const float CLICK_VOL = 0.45f;
const float DENIED_VOL = 0.55f;

const Color COL_DIM = {155, 155, 165, 255};
const Color COL_DISABLED = {95, 95, 105, 255};
const Color COL_DISABLED_SEL = {175, 175, 185, 255};
const Color COL_SUB = {185, 185, 195, 215};
const Color COL_SUB_OFF = {95, 95, 105, 185};
const Color COL_LINE = {230, 230, 236, 220};
const Color COL_DOT = {165, 18, 24, 240};
const Color COL_NOTICE = {195, 195, 205, 235};

// Function prototypes
int clampInt(int val, int minVal, int maxVal);
string findFile(const char* path);
void saveLevel(int level);
int loadSavedLevel();
bool runPenalty(int level, bool* windowClosed);
void drawCentered(Font font, const char* text, float cx, float y, float size, Color col, float spacing = 1.5f);

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(WIN_W, WIN_H, "Rythm Hell");
    SetWindowMinSize(800, 520);
    MaximizeWindow();
    SetExitKey(KEY_NULL);
    SetTargetFPS(TARGET_FPS);
    InitAudioDevice();

    int savedLevel = loadSavedLevel();
    NotesSaveData notesSave = LoadNotesSave();
    HighScoreData highScores = LoadHighScores(); // persists even across New Game!

    // Per-run tutorial flags (reset on EVERY New Game, never saved to disk)
    bool showRhythmTutorial = false;
    bool showPenaltyTutorial = false;

    CleanFont titleFont = LoadCleanSerifFont(144);
    CleanFont menuFont = LoadCleanSansFont(44);

    Texture2D bloodSplash{};
    string splashPath = findFile("assets/title_blood_splash.png");
    if (!splashPath.empty()) {
        bloodSplash = LoadTexture(splashPath.c_str());
        if (bloodSplash.id > 0) SetTextureFilter(bloodSplash, TEXTURE_FILTER_POINT);
    }

    Music ambience{};
    string ambPath = findFile("assets/sfx/ambience.wav");
    if (!ambPath.empty()) {
        ambience = LoadMusicStream(ambPath.c_str());
        ambience.looping = true;
        SetMusicVolume(ambience, AMBIENCE_VOL);
        PlayMusicStream(ambience);
    }

    Sound clickSfx{};
    string clickPath = findFile("assets/sfx/chest_open.wav");
    if (!clickPath.empty()) {
        clickSfx = LoadSound(clickPath.c_str());
        SetSoundVolume(clickSfx, CLICK_VOL);
    }

    Sound deniedSfx{};
    string deniedPath = findFile("assets/sfx/door_locked.wav");
    if (!deniedPath.empty()) {
        deniedSfx = LoadSound(deniedPath.c_str());
        SetSoundVolume(deniedSfx, DENIED_VOL);
    }

    // Connect maze events to rhythm, confessor, penalty, tutorial, level.json, and notes.json
    MazeCallbacks callbacks{};
    callbacks.onLevelCompleted = [&](int level) {
        savedLevel = clampInt(level, 1, MAX_LEVELS);
        saveLevel(savedLevel);
    };
    callbacks.onChestChallenge = [&](int level, int chestIndex, bool* windowClosed) {
        if (showRhythmTutorial) {
            showRhythmTutorial = false;
            if (!RunSectionTutorial(TutorialSection::RHYTHM)) {
                if (windowClosed) *windowClosed = true;
                return false;
            }
        }
        const int chestCount = getLevelConfig(level).chestCount;
        const int rhythmLevel = getRhythmLevelForChest(chestCount, chestIndex);
        RhythmOutcome outcome = RunRhythmSection(rhythmLevel, false);
        if (outcome == RhythmOutcome::WINDOW_CLOSED) {
            if (windowClosed) *windowClosed = true;
            return false;
        }
        return outcome == RhythmOutcome::WIN;
    };
    callbacks.onChestOpened = [&](int level, int chestIndex) {
        vector<LoreNote> chestNotes = GetNotesForChest(level, chestIndex);
        for (const LoreNote& note : chestNotes) {
            notesSave.addNote(note.id);
        }
        SaveNotesSave(notesSave);
    };
    callbacks.onConfessorChallenge = [&](int level, bool* windowClosed) {
        ConfessorOutcome result = RunConfessorSection(level, notesSave);
        if (result == ConfessorOutcome::WINDOW_CLOSED) {
            if (windowClosed) *windowClosed = true;
            return false;
        }
        if (result == ConfessorOutcome::PASSED) {
            notesSave.markConfessed(level);
            SaveNotesSave(notesSave);
            return true;
        }

        // Wrong answer -> Penalty tutorial (first time on New Game) -> Night Watch Penalty -> Revelation
        if (showPenaltyTutorial) {
            showPenaltyTutorial = false;
            if (!RunSectionTutorial(TutorialSection::PENALTY)) {
                if (windowClosed) *windowClosed = true;
                return false;
            }
        }
        bool survived = runPenalty(level, windowClosed);
        if (windowClosed && *windowClosed) return false;
        if (!survived) return false;

        if (!RunRevelationScreen(level, notesSave)) {
            if (windowClosed) *windowClosed = true;
            return false;
        }
        notesSave.markPenaltyRevealed(level);
        SaveNotesSave(notesSave);
        return true;
    };
    callbacks.onPenaltyChallenge = [&](int level, bool* windowClosed) {
        if (showPenaltyTutorial) {
            showPenaltyTutorial = false;
            if (!RunSectionTutorial(TutorialSection::PENALTY)) {
                if (windowClosed) *windowClosed = true;
                return false;
            }
        }
        return runPenalty(level, windowClosed);
    };
    callbacks.onOpenTutorial = [&]() {
        return RunTutorialScreen();
    };

    int selected = 0;
    string notice;
    float noticeTimer = 0.0f;
    float menuFadeIn = 1.0f;
    bool quit = false;

    while (!WindowShouldClose() && !quit) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;

        if (ambience.stream.buffer != nullptr) UpdateMusicStream(ambience);
        if (noticeTimer > 0.0f) {
            noticeTimer -= dt;
            if (noticeTimer < 0.0f) noticeTimer = 0.0f;
        }
        if (menuFadeIn > 0.0f) {
            menuFadeIn -= dt * 1.6f;
            if (menuFadeIn < 0.0f) menuFadeIn = 0.0f;
        }

        int w = GetRenderWidth();
        int h = GetRenderHeight();
        float scale = h / 860.0f;
        if (scale < 0.82f) scale = 0.82f;
        float pixelStep = roundf(scale);
        if (pixelStep < 1.0f) pixelStep = 1.0f;
        pixelStep *= 2.0f;
        auto snapToPixelGrid = [pixelStep](float value) {
            return roundf(value / pixelStep) * pixelStep;
        };

        Vector2 mouse = GetMousePosition();
        if (GetScreenWidth() > 0 && GetScreenHeight() > 0) {
            mouse.x *= (float)w / GetScreenWidth();
            mouse.y *= (float)h / GetScreenHeight();
        }

        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) selected = (selected + MENU_COUNT - 1) % MENU_COUNT;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) selected = (selected + 1) % MENU_COUNT;
        if (IsKeyPressed(KEY_ESCAPE)) {
            quit = true;
            continue;
        }

        float titleSize = w * 0.095f;
        if (titleSize > 112.0f * scale) titleSize = 112.0f * scale;
        float titleY = snapToPixelGrid(h * 0.25f);

        float itemW = snapToPixelGrid(340.0f * scale);
        float itemH = snapToPixelGrid(58.0f * scale);
        float itemGap = snapToPixelGrid(8.0f * scale);
        float menuY = snapToPixelGrid(h * 0.54f);

        Rectangle rects[MENU_COUNT];
        int hovered = -1;
        for (int i = 0; i < MENU_COUNT; i++) {
            rects[i] = {
                snapToPixelGrid((w - itemW) * 0.5f),
                snapToPixelGrid(menuY + i * (itemH + itemGap)),
                itemW,
                itemH
            };
            if (CheckCollisionPointRec(mouse, rects[i])) {
                hovered = i;
                selected = i;
            }
        }

        int picked = -1;
        if (hovered >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) picked = hovered;
        else if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) picked = selected;

        if (picked == 0 || picked == 1) {
            int startLevel = 1;
            bool canStart = true;

            if (picked == 0) {
                if (clickSfx.frameCount > 0) PlaySound(clickSfx);
                saveLevel(0);
                savedLevel = 0;
                ResetNotesSave();
                notesSave = LoadNotesSave();

                // Always show the prologue + per-section tutorials on every New Game
                showRhythmTutorial = true;
                showPenaltyTutorial = true;
                if (ambience.stream.buffer != nullptr) PauseMusicStream(ambience);
                if (!RunConfessorPrologue() || !RunSectionTutorial(TutorialSection::MAZE)) {
                    quit = true;
                    continue;
                }
            } else {
                savedLevel = loadSavedLevel();
                notesSave = LoadNotesSave();
                showRhythmTutorial = false;
                showPenaltyTutorial = false;
                if (savedLevel >= 1) {
                    if (clickSfx.frameCount > 0) PlaySound(clickSfx);
                    startLevel = savedLevel;
                } else {
                    if (deniedSfx.frameCount > 0) PlaySound(deniedSfx);
                    notice = "No saved level in level.json yet - start a New Game first.";
                    noticeTimer = 3.0f;
                    canStart = false;
                }
            }

            if (canStart) {
                if (ambience.stream.buffer != nullptr) PauseMusicStream(ambience);
                MazeSessionExit exitReason = RunMazeSection(startLevel, callbacks);
                savedLevel = loadSavedLevel();
                highScores = LoadHighScores();

                if (exitReason == MazeSessionExit::WINDOW_CLOSED || exitReason == MazeSessionExit::EXIT_GAME) {
                    quit = true;
                } else if (ambience.stream.buffer != nullptr) {
                    ResumeMusicStream(ambience);
                }
                menuFadeIn = 1.0f;
                continue;
            }
        } else if (picked == 2) {
            if (!RunTutorialScreen()) quit = true;
            continue;
        } else if (picked == 3) {
            quit = true;
            continue;
        }

        BeginDrawing();
        ClearBackground(BLACK);

        Vector2 titleSz = MeasureTextEx(titleFont.font, GAME_TITLE, titleSize, 4.0f);
        float titleX = snapToPixelGrid((w - titleSz.x) * 0.5f);
        DrawTextEx(titleFont.font, GAME_TITLE, {titleX, titleY}, titleSize, 4.0f, {246, 246, 248, 255});

        if (bloodSplash.id > 0) {
            float splashW = titleSz.x * 1.18f;
            float splashH = splashW * ((float)bloodSplash.height / bloodSplash.width);
            Rectangle src = {0, 0, (float)bloodSplash.width, (float)bloodSplash.height};
            Rectangle dst = {w * 0.5f - splashW * 0.5f, titleY + titleSz.y * 0.52f - splashH * 0.46f, splashW, splashH};
            DrawTexturePro(bloodSplash, src, dst, {0, 0}, 0.0f, WHITE);
        }

        float fontSize = 26.0f * scale;
        float subSize = 13.5f * scale;

        for (int i = 0; i < MENU_COUNT; i++) {
            bool sel = (selected == i);
            bool disabled = (i == 1 && savedLevel <= 0);

            drawPixelBox(rects[i],
                         sel ? Color{34, 8, 14, 235} : Color{8, 8, 12, 210},
                         sel ? Color{165, 18, 24, 255} : Color{82, 45, 54, 220},
                         pixelStep);

            Color col = sel
                ? (disabled ? COL_DISABLED_SEL : WHITE)
                : (disabled ? COL_DISABLED : COL_DIM);

            Vector2 sz = MeasureTextEx(menuFont.font, MENU_LABELS[i], fontSize, 2.0f);
            float tx = snapToPixelGrid((w - sz.x) * 0.5f);
            float ty = snapToPixelGrid(rects[i].y + (i == 1 ? 6.0f * scale : (rects[i].height - sz.y) * 0.5f));

            DrawTextEx(menuFont.font, MENU_LABELS[i], {tx, ty}, fontSize, 2.0f, col);

            if (i == 1) {
                const char* sub = (savedLevel >= 1) ? TextFormat("Level %d", savedLevel) : "No Save";
                Color subCol = (savedLevel >= 1) ? COL_SUB : COL_SUB_OFF;
                drawCentered(menuFont.font, sub, w * 0.5f, ty + sz.y + 2.0f * scale, subSize, subCol, 1.0f);
            }

            if (sel) {
                float lineY = snapToPixelGrid((i == 1) ? (ty + sz.y + 20.0f * scale) : (ty + sz.y + 5.0f * scale));
                DrawRectangle((int)snapToPixelGrid(tx - 12.0f * scale), (int)lineY,
                              (int)snapToPixelGrid(sz.x + 24.0f * scale), (int)pixelStep, COL_LINE);
                float dotSize = pixelStep * 2.0f;
                DrawRectangle((int)snapToPixelGrid(tx - 24.0f * scale),
                              (int)snapToPixelGrid(ty + sz.y * 0.5f - dotSize * 0.5f),
                              (int)dotSize, (int)dotSize, COL_DOT);
            }
        }

        if (noticeTimer > 0.0f && !notice.empty()) {
            float fade = noticeTimer / 0.6f;
            if (fade > 1.0f) fade = 1.0f;
            float ny = menuY + MENU_COUNT * (itemH + itemGap) + 18.0f * scale;
            Color col = COL_NOTICE;
            col.a = (unsigned char)(235 * fade);
            drawCentered(menuFont.font, notice.c_str(), w * 0.5f, ny, 15.0f * scale, col, 0.8f);
        }

        // Show persistent overall best time (sum of best times across levels)
        int clearedCount = 0;
        float sumBest = SumCompletedBestTimes(highScores, &clearedCount);
        if (highScores.overallBestTime > 0.0f) {
            int s = (int)floorf(highScores.overallBestTime);
            drawCentered(menuFont.font,
                         TextFormat("OVERALL BEST (10/10): %02d:%02d", s / 60, s % 60),
                         w * 0.5f, h - 42.0f * scale, 15.0f * scale, {235, 200, 120, 235}, 1.0f);
        } else if (clearedCount > 0) {
            int s = (int)floorf(sumBest);
            drawCentered(menuFont.font,
                         TextFormat("BEST SUM (%d/10): %02d:%02d", clearedCount, s / 60, s % 60),
                         w * 0.5f, h - 42.0f * scale, 14.0f * scale, {195, 180, 145, 205}, 1.0f);
        }

        drawFadeOverlay(w, h, menuFadeIn);
        EndDrawing();
    }

    if (bloodSplash.id > 0) UnloadTexture(bloodSplash);
    titleFont.unload();
    menuFont.unload();
    if (ambience.stream.buffer != nullptr) {
        StopMusicStream(ambience);
        UnloadMusicStream(ambience);
    }
    if (clickSfx.frameCount > 0) UnloadSound(clickSfx);
    if (deniedSfx.frameCount > 0) UnloadSound(deniedSfx);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}

int clampInt(int val, int minVal, int maxVal) {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

string findFile(const char* path) {
    if (FileExists(path)) return path;
    string parent = string("../") + path;
    if (FileExists(parent.c_str())) return parent;
    return "";
}

void saveLevel(int level) {
    level = clampInt(level, 0, MAX_LEVELS);
    ofstream outFile(SAVE_FILE, ios::trunc);
    if (!outFile.is_open()) return;
    outFile << "{\n  \"last_completed_level\": " << level << "\n}\n";
    outFile.close();
}

int loadSavedLevel() {
    ifstream inFile(SAVE_FILE);
    if (!inFile.is_open()) {
        saveLevel(0);
        return 0;
    }

    ostringstream ss;
    ss << inFile.rdbuf();
    string text = ss.str();
    inFile.close();

    string key = "\"last_completed_level\"";
    size_t pos = text.find(key);
    if (pos == string::npos) return 0;

    size_t colon = text.find(':', pos + key.size());
    if (colon == string::npos) return 0;

    size_t i = colon + 1;
    while (i < text.size() && isspace((unsigned char)text[i])) i++;

    int value = 0;
    bool found = false;
    while (i < text.size() && isdigit((unsigned char)text[i])) {
        value = value * 10 + (text[i] - '0');
        found = true;
        i++;
    }
    return found ? clampInt(value, 0, MAX_LEVELS) : 0;
}

bool runPenalty(int level, bool* windowClosed) {
    if (windowClosed) *windowClosed = false;

    int w = GetRenderWidth();
    int h = GetRenderHeight();
    if (w < 640) w = 640;
    if (h < 480) h = 480;

    PenaltyAssets assets{};
    LoadPenaltyAssets(&assets);

    PenaltyState penalty{};
    int pLevel = clampInt(level, 1, 6);
    InitPenalty(&penalty, pLevel, w, h);
    penalty.attemptCount = 0;
    ResetPenalty(&penalty, pLevel);

    bool survived = false;
    bool done = false;
    float penaltyFadeIn = 1.0f;

    while (!WindowShouldClose() && !done) {
        int curW = GetRenderWidth();
        int curH = GetRenderHeight();
        if (curW > 0 && curH > 0 && (curW != penalty.screenWidth || curH != penalty.screenHeight)) {
            if (penalty.lightMaskLoaded) UnloadRenderTexture(penalty.lightMask);
            penalty.screenWidth = curW;
            penalty.screenHeight = curH;
            penalty.lightMask = LoadRenderTexture(curW, curH);
            penalty.lightMaskLoaded = (penalty.lightMask.id != 0);
        }

        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;

        PenaltyOutcome outcome = UpdatePenalty(&penalty, &assets, dt);
        if (outcome == PENALTY_SURVIVED) {
            survived = true;
            done = true;
        } else if (outcome == PENALTY_EXIT_TO_MENU) {
            survived = false;
            done = true;
        }

        if (penaltyFadeIn > 0.0f) {
            penaltyFadeIn -= dt * 2.0f;
            if (penaltyFadeIn < 0.0f) penaltyFadeIn = 0.0f;
        }
        RenderPenaltyLightMask(&penalty);
        BeginDrawing();
        DrawPenalty(&penalty, &assets);
        drawFadeOverlay(penalty.screenWidth, penalty.screenHeight, penaltyFadeIn);
        EndDrawing();
    }

    if (WindowShouldClose() && windowClosed) *windowClosed = true;
    CleanupPenalty(&penalty);
    UnloadPenaltyAssets(&assets);
    return survived;
}

void drawCentered(Font font, const char* text, float cx, float y, float size, Color col, float spacing) {
    Vector2 sz = MeasureTextEx(font, text, size, spacing);
    DrawTextEx(font, text, {cx - sz.x * 0.5f, y}, size, spacing, col);
}
