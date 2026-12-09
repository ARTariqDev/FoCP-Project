#include "raylib.h"
#include <vector>
#include <string>
#include <cmath>
#include <cstdlib>
#include <ctime>

enum GameState {
    TITLE_SCREEN,
    PLAYING,
    GAME_OVER
};

struct Note {
    int lane;               // 0 = D, 1 = F, 2 = J, 3 = K
    float y;                // Current vertical position
    bool active;            // Still in play
    bool mutated;           // Becomes more horror mid-fall
    float mutateThreshold;  // Y-ratio where it transforms
};

// Loads an image safely even if a JPEG file was renamed to .png
Texture2D LoadImageSmart(const char* baseName) {
    std::string pngPath = std::string(baseName) + ".png";
    std::string jpgPath = std::string(baseName) + ".jpg";

    Image img = { 0 };
    if (FileExists(pngPath.c_str())) {
        img = LoadImage(pngPath.c_str());
        if (img.data == nullptr) {
            // File has .png name but contains JPEG bytes; force load as .jpg
            int dataSize = 0;
            unsigned char* fileData = LoadFileData(pngPath.c_str(), &dataSize);
            if (fileData != nullptr) {
                img = LoadImageFromMemory(".jpg", fileData, dataSize);
                UnloadFileData(fileData);
            }
        }
    } else if (FileExists(jpgPath.c_str())) {
        img = LoadImage(jpgPath.c_str());
    }

    Texture2D tex = { 0 };
    if (img.data != nullptr) {
        tex = LoadTextureFromImage(img);
        UnloadImage(img);
    }
    return tex;
}

void DrawBloodyInstrument(int type, float x, float y, float scale) {
    Color woodDark = { 38, 16, 16, 255 };
    Color stringCol = { 120, 110, 110, 180 };
    Color blood = { 145, 5, 5, 220 };

    if (type % 3 == 0) {
        // Shattered Cello / Violin
        DrawEllipse((int)x, (int)y, 28 * scale, 42 * scale, woodDark);
        DrawEllipse((int)x, (int)(y - 35 * scale), 20 * scale, 28 * scale, woodDark);
        DrawRectangle((int)(x - 4 * scale), (int)(y - 105 * scale), (int)(8 * scale), (int)(75 * scale), { 25, 10, 10, 255 });
        for (int i = -1; i <= 1; i++) {
            DrawLine((int)(x + i * 3 * scale), (int)(y - 100 * scale), (int)(x + i * 3 * scale), (int)(y + 30 * scale), stringCol);
        }
        DrawCircle((int)(x - 10 * scale), (int)(y + 10 * scale), 12 * scale, blood);
        DrawRectangle((int)(x - 12 * scale), (int)(y + 10 * scale), (int)(5 * scale), (int)(38 * scale), blood);
    } else if (type % 3 == 1) {
        // Twisted Brass Horn
        DrawTriangle(
            { x, y - 50 * scale },
            { x - 35 * scale, y + 40 * scale },
            { x + 35 * scale, y + 40 * scale },
            { 65, 50, 20, 255 }
        );
        DrawCircle((int)x, (int)(y + 40 * scale), 35 * scale, { 30, 20, 10, 255 });
        DrawCircle((int)(x + 15 * scale), (int)(y + 35 * scale), 14 * scale, blood);
    } else {
        // Broken Piano Keys
        float startX = x - 45 * scale;
        for (int k = 0; k < 6; k++) {
            float drop = (k == 2 || k == 4) ? 14 * scale : 0;
            DrawRectangle((int)(startX + k * 15 * scale), (int)(y + drop), (int)(13 * scale), (int)(55 * scale), { 170, 160, 150, 255 });
            if (k % 2 == 0) {
                DrawRectangle((int)(startX + k * 15 * scale + 8 * scale), (int)y, (int)(8 * scale), (int)(32 * scale), { 15, 10, 10, 255 });
            }
        }
        DrawCircle((int)(x - 5 * scale), (int)(y + 20 * scale), 16 * scale, blood);
    }
}

void DrawLaneHorrorSymbol(int lane, float centerX, float y, float width) {
    Color symbolCol = { 180, 20, 20, 50 };
    if (lane == 0) {
        // Lane D: Pentagram / Ritual Star
        DrawPolyLines({ centerX, y }, 5, width * 0.35f, 18.0f, symbolCol);
        DrawCircleLines((int)centerX, (int)y, width * 0.36f, symbolCol);
    } else if (lane == 1) {
        // Lane F: Weeping Eye
        DrawEllipseLines((int)centerX, (int)y, width * 0.35f, width * 0.18f, symbolCol);
        DrawCircle((int)centerX, (int)y, width * 0.12f, symbolCol);
        DrawLine((int)centerX, (int)(y + width * 0.18f), (int)centerX, (int)(y + width * 0.45f), symbolCol);
    } else if (lane == 2) {
        // Lane J: Inverted Cross
        DrawRectangle((int)(centerX - 4), (int)(y - width * 0.35f), 8, (int)(width * 0.7f), symbolCol);
        DrawRectangle((int)(centerX - width * 0.25f), (int)(y + width * 0.1f), (int)(width * 0.5f), 8, symbolCol);
    } else {
        // Lane K: Skull Silhouette
        DrawCircle((int)centerX, (int)(y - 8), width * 0.24f, symbolCol);
        DrawRectangle((int)(centerX - width * 0.14f), (int)(y + 6), (int)(width * 0.28f), (int)(width * 0.18f), symbolCol);
    }
}

int main() {
    srand((unsigned int)time(nullptr));

    // 1. Dynamic Fullscreen Window with Keyboard Focus
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Dance Into Hell");
    ChangeDirectory(GetApplicationDirectory()); // Lock working directory to folder containing main.exe

    int monitor = GetCurrentMonitor();
    int screenW = GetMonitorWidth(monitor);
    int screenH = GetMonitorHeight(monitor);
    SetWindowSize(screenW, screenH);
    ToggleBorderlessWindowed();
    SetWindowFocused();
    SetTargetFPS(60);

    // 2. Initialize Audio Device & Load Your 4 MP3 Sounds
    InitAudioDevice();
    Music bgHorrorMusic = LoadMusicStream("assets/rythm/horror_bg.mp3");
    Sound sfxHit        = LoadSound("assets/rythm/note_hit_horror.mp3");
    Sound sfxMiss       = LoadSound("assets/rythm/note_miss_horror.mp3");
    Sound sfxDeathScare = LoadSound("assets/rythm/death_scare.mp3");
    SetMusicVolume(bgHorrorMusic, 0.75f);

    // 3. Load Title Screen Background, Character Sprite & Custom Horror Font
    Texture2D titleBg = LoadImageSmart("assets/rythm/title_bg");
    Texture2D charTex = LoadImageSmart("assets/rythm/character");

    Font horrorFont = LoadFontEx("assets/rythm/horror_font.ttf", 96, 0, 250);
    if (horrorFont.texture.id == 0) {
        horrorFont = GetFontDefault();
    } else {
        SetTextureFilter(horrorFont.texture, TEXTURE_FILTER_BILINEAR);
    }

    // 4 Dark-Theme Distinct Lane Colors
    Color laneColors[4] = {
        { 140, 14, 28, 255 },   // Lane 1 (D): Dried Crimson
        { 82, 22, 115, 255 },   // Lane 2 (F): Bruised Abyssal Violet
        { 18, 88, 66, 255 },    // Lane 3 (J): Corpse Decay Teal
        { 150, 74, 12, 255 }    // Lane 4 (K): Rusted Dried Blood Amber
    };
    const char* keyLabels[4] = { "D", "F", "J", "K" };
    int keyCodes[4] = { KEY_D, KEY_F, KEY_J, KEY_K };

    GameState state = TITLE_SCREEN;
    const float LEVEL_DURATION = 90.0f; // 1.5 Minutes (90 seconds)
    float levelTimer = 0.0f;
    float spawnTimer = 0.0f;

    int hits = 0;
    int misses = 0;

    // Character Stepping State
    int charLane = 1;
    float charStepAnim = 0.0f;
    float screenShake = 0.0f;
    float scareFlashAlpha = 0.0f;
    float hitFlashTimer[4] = { 0, 0, 0, 0 };

    std::vector<Note> notes;

    auto ResetLevel = [&]() {
        notes.clear();
        levelTimer = 0.0f;
        spawnTimer = 0.3f;
        hits = 0;
        misses = 0;
        charLane = 1;
        charStepAnim = 0.0f;
        screenShake = 0.0f;
        scareFlashAlpha = 0.0f;
        for (int i = 0; i < 4; i++) hitFlashTimer[i] = 0.0f;
        StopMusicStream(bgHorrorMusic);
        PlayMusicStream(bgHorrorMusic);
    };

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // Keep dynamic resolution synced with user's screen
        screenW = GetScreenWidth();
        screenH = GetScreenHeight();
        float boardWidth = screenW * 0.44f;
        float boardX = (screenW - boardWidth) * 0.5f;
        float laneWidth = boardWidth / 4.0f;
        float hitZoneY = screenH * 0.82f;
        float hitWindow = screenH * 0.095f;

        // ---------------- UPDATE ----------------
        if (state == TITLE_SCREEN) {
            Rectangle startBtn = {
                screenW * 0.5f - (screenW * 0.24f),
                screenH * 0.72f,
                screenW * 0.48f,
                screenH * 0.11f
            };

            if ((CheckCollisionPointRec(GetMousePosition(), startBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) || IsKeyPressed(KEY_ENTER)) {
                ResetLevel();
                state = PLAYING;
            }
        }
        else if (state == PLAYING) {
            UpdateMusicStream(bgHorrorMusic);
            levelTimer += dt;

            if (charStepAnim > 0) charStepAnim -= dt * 5.0f;
            if (screenShake > 0) screenShake -= dt * 25.0f;
            if (scareFlashAlpha > 0) scareFlashAlpha -= dt * 2.5f;
            for (int i = 0; i < 4; i++) {
                if (hitFlashTimer[i] > 0) hitFlashTimer[i] -= dt * 4.0f;
            }

            // Difficulty progression (0.0 at start -> 1.0 at 90s)
            float progress = levelTimer / LEVEL_DURATION;
            if (progress > 1.0f) progress = 1.0f;

            // Speed ramps up over time
            float currentNoteSpeed = screenH * (0.36f + 0.46f * progress);

            // Spawn interval shrinks and becomes more random over time
            spawnTimer -= dt;
            if (spawnTimer <= 0.0f) {
                int randomLane = rand() % 4;
                float mutatePoint = 0.28f + ((rand() % 35) / 100.0f);
                notes.push_back({ randomLane, -40.0f, true, false, mutatePoint });

                if (progress > 0.45f && (rand() % 100) < (int)(progress * 35)) {
                    int secondLane = (randomLane + 1 + (rand() % 3)) % 4;
                    notes.push_back({ secondLane, -40.0f, true, false, mutatePoint });
                }

                float baseInterval = 0.85f - (0.50f * progress);
                float randomJitter = ((rand() % 100) / 100.0f) * (0.35f * progress);
                spawnTimer = baseInterval + randomJitter;
                if (spawnTimer < 0.24f) spawnTimer = 0.24f;
            }

            // Player Input (D, F, J, K)
            for (int i = 0; i < 4; i++) {
                if (IsKeyPressed(keyCodes[i])) {
                    charLane = i;

                    int bestIndex = -1;
float bestDist = 999999.0f;
for (int idx = 0; idx < (int)notes.size(); idx++) {
if (notes[idx].active && notes[idx].lane == i) {
float dist = fabsf(notes[idx].y - hitZoneY);
if (dist <= hitWindow && dist < bestDist) {
bestDist = dist;
bestIndex = idx;
}
}
}
if (bestIndex != -1) {
notes[bestIndex].active = false;
hits++;
charStepAnim = 1.0f;
hitFlashTimer[i] = 1.0f;
PlaySound(sfxHit);
} else {
misses++;
screenShake = 8.0f;
scareFlashAlpha = 0.35f;
PlaySound(sfxMiss);
}
}
}
// Update Falling Notes
for (auto& n : notes) {
if (!n.active) continue;
n.y += currentNoteSpeed * dt;
if (!n.mutated && n.y >= screenH * n.mutateThreshold) {
n.mutated = true;
}
if (n.y > hitZoneY + hitWindow) {
n.active = false;
misses++;
screenShake = 10.0f;
scareFlashAlpha = 0.45f;
PlaySound(sfxMiss);
}
}
// Check 1.5 Minute Level Completion Condition
if (levelTimer >= LEVEL_DURATION) {
StopMusicStream(bgHorrorMusic);
int total = hits + misses;
float hitRate = (total > 0) ? ((float)hits / total) * 100.0f : 0.0f;
if (hitRate >= 60.0f) {
state = TITLE_SCREEN;
} else {
PlaySound(sfxDeathScare);
state = GAME_OVER;
}
}
}
else if (state == GAME_OVER) {
if (IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
state = TITLE_SCREEN;
}
}
// ---------------- DRAW ----------------
BeginDrawing();
ClearBackground({ 10, 6, 8, 255 });
Vector2 shakeOffset = { 0, 0 };
if (screenShake > 0) {
shakeOffset.x = (float)((rand() % 100 - 50) / 50.0f) * screenShake;
shakeOffset.y = (float)((rand() % 100 - 50) / 50.0f) * screenShake;
}
if (state == TITLE_SCREEN) {
if (titleBg.id > 0) {
DrawTexturePro(
titleBg,
{ 0, 0, (float)titleBg.width, (float)titleBg.height },
{ 0, 0, (float)screenW, (float)screenH },
{ 0, 0 }, 0.0f, WHITE
);
}
// Dark vignette overlay so text stands out clearly over the bloody violin & horn
DrawRectangle(0, 0, screenW, screenH, { 5, 2, 2, 120 });
float bannerY = screenH * 0.16f;
float bannerH = screenH * 0.25f;
DrawRectangle(0, (int)bannerY, screenW, (int)bannerH, { 10, 0, 0, 175 });
DrawRectangleLinesEx({ -5, bannerY, (float)screenW + 10, bannerH }, 2, { 160, 15, 15, 210 });
const char* title = "SYMPHONY OF THE DAMNED";
float titleSize = screenW * 0.052f;
float titleSpacing = 4.0f;
Vector2 titleDim = MeasureTextEx(horrorFont, title, titleSize, titleSpacing);
Vector2 titlePos = { (screenW - titleDim.x) * 0.5f, bannerY + bannerH * 0.18f };
DrawTextEx(horrorFont, title, { titlePos.x + 5, titlePos.y + 5 }, titleSize, titleSpacing, BLACK);
DrawTextEx(horrorFont, title, { titlePos.x - 2, titlePos.y }, titleSize, titleSpacing, { 190, 10, 10, 255 });
DrawTextEx(horrorFont, title, titlePos, titleSize, titleSpacing, { 242, 232, 225, 255 });
const char* sub = "Survive 90 seconds with at least 60% accuracy... or perish.";
float subSize = screenW * 0.018f;
float subSpacing = 2.0f;
Vector2 subDim = MeasureTextEx(horrorFont, sub, subSize, subSpacing);
Vector2 subPos = { (screenW - subDim.x) * 0.5f, bannerY + bannerH * 0.68f };
DrawTextEx(horrorFont, sub, { subPos.x + 2, subPos.y + 2 }, subSize, subSpacing, BLACK);
DrawTextEx(horrorFont, sub, subPos, subSize, subSpacing, { 235, 175, 175, 255 });
Rectangle startBtn = {
screenW * 0.5f - (screenW * 0.24f),
screenH * 0.72f,
screenW * 0.48f,
screenH * 0.11f
};
bool hovered = CheckCollisionPointRec(GetMousePosition(), startBtn);
DrawRectangle((int)startBtn.x + 6, (int)startBtn.y + 6, (int)startBtn.width, (int)startBtn.height, { 0, 0, 0, 210 });
DrawRectangleRec(startBtn, hovered ? Color{ 140, 10, 10, 245 } : Color{ 45, 4, 4, 235 });
DrawRectangleLinesEx(startBtn, 3, hovered ? Color{ 255, 80, 80, 255 } : Color{ 190, 25, 25, 255 });
const char* btnText = "Start Dnacing into the Hell";
float btnFont = screenW * 0.023f;
float btnSpacing = 2.5f;
Vector2 btnDim = MeasureTextEx(horrorFont, btnText, btnFont, btnSpacing);
Vector2 btnPos = {
startBtn.x + (startBtn.width - btnDim.x) * 0.5f,
startBtn.y + (startBtn.height - btnDim.y) * 0.5f
};
DrawTextEx(horrorFont, btnText, { btnPos.x + 3, btnPos.y + 3 }, btnFont, btnSpacing, BLACK);
DrawTextEx(horrorFont, btnText, btnPos, btnFont, btnSpacing, { 248, 240, 235, 255 });
}
else if (state == PLAYING) {
float marginCenterL = boardX * 0.5f;
float marginCenterR = boardX + boardWidth + (screenW - (boardX + boardWidth)) * 0.5f;
float instScale = (boardX / 260.0f);
if (instScale > 1.2f) instScale = 1.2f;
for (int m = 0; m < 3; m++) {
float my = screenH * (0.20f + m * 0.30f);
DrawCircle((int)marginCenterL, (int)my, 55 * instScale, { 100, 4, 4, 90 });
DrawBloodyInstrument(m, marginCenterL + shakeOffset.x, my + shakeOffset.y, instScale);
DrawCircle((int)marginCenterR, (int)my, 55 * instScale, { 100, 4, 4, 90 });
DrawBloodyInstrument(m + 1, marginCenterR + shakeOffset.x, my + shakeOffset.y, instScale);
}
for (int i = 0; i < 4; i++) {
float lx = boardX + i * laneWidth + shakeOffset.x;
Color bgCol = laneColors[i];
bgCol.a = 75;
if (IsKeyDown(keyCodes[i])) {
bgCol.a = 155;
}
DrawRectangle((int)lx, 0, (int)laneWidth, screenH, bgCol);
DrawRectangleLines((int)lx, 0, (int)laneWidth, screenH, { 50, 15, 15, 255 });
DrawLaneHorrorSymbol(i, lx + laneWidth * 0.5f, screenH * 0.30f, laneWidth);
DrawLaneHorrorSymbol(i, lx + laneWidth * 0.5f, screenH * 0.60f, laneWidth);
// Target Hit Tile at bottom
Rectangle tileRect = { lx + 8, hitZoneY - 24 + shakeOffset.y, laneWidth - 16, 48 };
Color tileFill = (hitFlashTimer[i] > 0) ? Color{ 180, 20, 20, 240 } : Color{ 25, 12, 14, 230 };
DrawRectangleRec(tileRect, tileFill);
DrawRectangleLinesEx(tileRect, 3, laneColors[i]);
int kFont = 28;
DrawText(keyLabels[i],
(int)(lx + laneWidth * 0.5f - MeasureText(keyLabels[i], kFont) * 0.5f),
(int)(hitZoneY + 34), kFont, { 220, 200, 200, 240 });
}
// Falling Notes
for (const auto& n : notes) {
if (!n.active) continue;
float nx = boardX + n.lane * laneWidth + laneWidth * 0.5f + shakeOffset.x;
float ny = n.y + shakeOffset.y;
if (!n.mutated) {
DrawCircle((int)nx, (int)ny, laneWidth * 0.25f, laneColors[n.lane]);
DrawCircleLines((int)nx, (int)ny, laneWidth * 0.25f, WHITE);
} else {
float pulse = 1.0f + 0.15f * sinf((float)GetTime() * 25.0f);
float r = laneWidth * 0.31f * pulse;
DrawTriangle(
{ nx - r * 0.6f, ny },
{ nx + r * 0.6f, ny },
{ nx, ny - r * 2.4f },
{ 160, 0, 0, 200 }
);
DrawPoly({ nx, ny }, 6, r, (float)GetTime() * 180.0f, { 180, 0, 10, 255 });
DrawCircle((int)nx, (int)ny, r * 0.45f, BLACK);
DrawCircle((int)nx, (int)ny, r * 0.18f, RED);
}
}
// Character Stepping on the Tile
float charX = boardX + charLane * laneWidth + laneWidth * 0.5f + shakeOffset.x;
float stompOffset = (charStepAnim > 0) ? sinf(charStepAnim * PI) * 20.0f : 0.0f;
float charY = hitZoneY - 8.0f - stompOffset + shakeOffset.y;
if (charStepAnim > 0.1f) {
DrawEllipseLines((int)charX, (int)hitZoneY, laneWidth * 0.44f * charStepAnim, 18.0f, { 255, 50, 50, 255 });
}
if (charTex.id > 0) {
float spriteW = laneWidth * 0.72f;
float spriteH = spriteW * ((float)charTex.height / (float)charTex.width);
DrawTexturePro(
charTex,
{ 0, 0, (float)charTex.width, (float)charTex.height },
{ charX - spriteW * 0.5f, charY - spriteH + 14.0f, spriteW, spriteH },
{ 0, 0 }, 0.0f, WHITE
);
} else {
DrawTriangle(
{ charX, charY - 75 },
{ charX - 26, charY },
{ charX + 26, charY },
{ 20, 18, 25, 255 }
);
DrawCircle((int)charX, (int)(charY - 85), 16, { 210, 195, 195, 255 });
DrawCircle((int)(charX - 5), (int)(charY - 87), 3, RED);
DrawCircle((int)(charX + 5), (int)(charY - 87), 3, RED);
float leftFootY = (charLane % 2 == 0) ? charY + 4 : charY - 4;
float rightFootY = (charLane % 2 != 0) ? charY + 4 : charY - 4;
DrawRectangle((int)(charX - 16), (int)leftFootY, 12, 8, { 150, 15, 15, 255 });
DrawRectangle((int)(charX + 4), (int)rightFootY, 12, 8, { 150, 15, 15, 255 });
}
// HUD
int totalNotes = hits + misses;
float currentRate = (totalNotes > 0) ? ((float)hits / totalNotes) * 100.0f : 100.0f;
float timeLeft = LEVEL_DURATION - levelTimer;
if (timeLeft < 0) timeLeft = 0;
DrawText(TextFormat("TIME LEFT: %.1fs", timeLeft), 30, 25, 26, { 220, 200, 200, 255 });
Color rateColor = (currentRate >= 60.0f) ? Color{ 80, 220, 100, 255 } : Color{ 220, 30, 30, 255 };
DrawText(TextFormat("SOUL SYNC (GOAL 60%%): %.1f%%", currentRate), 30, 60, 26, rateColor);
DrawText(TextFormat("HITS: %d  |  MISSES: %d", hits, misses), 30, 95, 20, GRAY);
if (scareFlashAlpha > 0) {
DrawRectangle(0, 0, screenW, screenH, { 180, 0, 0, (unsigned char)(scareFlashAlpha * 255) });
}
}
else if (state == GAME_OVER) {
DrawRectangle(0, 0, screenW, screenH, { 45, 0, 0, 255 });
const char* overTxt = "YOU FAILED THE RITUAL";
float overSize = screenW * 0.05f;
Vector2 overDim = MeasureTextEx(horrorFont, overTxt, overSize, 3.0f);
DrawTextEx(horrorFont, overTxt, { (screenW - overDim.x) * 0.5f, screenH * 0.38f }, overSize, 3.0f, RED);
const char* retryTxt = "Your accuracy fell below 60%. Press ENTER or CLICK to return.";
float retrySize = screenW * 0.02f;
Vector2 retryDim = MeasureTextEx(horrorFont, retryTxt, retrySize, 2.0f);
DrawTextEx(horrorFont, retryTxt, { (screenW - retryDim.x) * 0.5f, screenH * 0.50f }, retrySize, 2.0f, WHITE);
}
EndDrawing();
}
// Cleanup
if (titleBg.id > 0) UnloadTexture(titleBg);
if (charTex.id > 0) UnloadTexture(charTex);
if (horrorFont.texture.id != GetFontDefault().texture.id) UnloadFont(horrorFont);
UnloadMusicStream(bgHorrorMusic);
UnloadSound(sfxHit);
UnloadSound(sfxMiss);
UnloadSound(sfxDeathScare);
CloseAudioDevice();
CloseWindow();
return 0;
}