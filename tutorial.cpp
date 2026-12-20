#include "tutorial.hpp"
#include "ui_fonts.hpp"
#include "raylib.h"

#include <cmath>
#include <string>

using namespace std;

const int PAGE_COUNT = 3;
const char* TAB_NAMES[PAGE_COUNT] = {
    "1. MAZE & SURVIVAL",
    "2. STALKER & LURES",
    "3. RITUAL & PENALTY"
};

const Color COL_TEXT = {215, 215, 225, 255};
const Color COL_SOFT = {205, 205, 215, 255};
const Color COL_MUTED = {165, 165, 180, 255};
const Color COL_GOLD = {235, 200, 120, 255};
const Color COL_CYAN = {140, 240, 255, 255};
const Color COL_GREEN = {120, 245, 205, 255};
const Color COL_RED = {220, 95, 100, 255};

struct TutAssets {
    CleanFont serifFont;
    CleanFont sansFont;
    Texture2D floorTex{};
    Texture2D wallTex{};
    Texture2D chestTex{};
    Texture2D exitTex{};
    Texture2D torchTex{};
    Texture2D bonesTex{};
    Texture2D playerWalkTex{};
    Texture2D playerRunTex{};
    Texture2D lureTex{};
    Texture2D monsterTex{};
    Texture2D jumpscareTex{};
    Texture2D bedroomTex{};
    Texture2D hollowFaceTex{};
};

// Helper prototypes
string findTutFile(const char* path);
Texture2D loadTutTex(const char* path, int filter = TEXTURE_FILTER_POINT);
void freeTex(Texture2D& tex);
void drawBorder(Rectangle rec, float roundness, int segs, float thick, Color col);
void drawCenteredText(Font font, const char* txt, float cx, float y, float size, Color col, float spacing = 1.0f);
void drawFullTex(Texture2D tex, Rectangle dst, Color tint = WHITE);
void drawSheet(Texture2D sheet, int cols, int rows, int col, int row, Rectangle dst, bool flipX = false, Color tint = WHITE);
void drawCard(Font font, Rectangle card, const char* title, float titleSize, float s);
void drawCorridor(const TutAssets& a, Rectangle box, float tile);
void drawKey(Font font, Rectangle rec, const char* label, float fontSize, bool lit, float s);
void drawArrow(Vector2 from, Vector2 to, float thick, Color col);
void drawNavBtn(Font font, Rectangle rec, const char* txt, bool primary, Vector2 mouse, float s);

void drawMoveCard(const TutAssets& a, Rectangle c, float s, float t);
void drawChestCard(const TutAssets& a, Rectangle c, float s, float t);
void drawTimerCard(const TutAssets& a, Rectangle c, float s, float t);
void drawStalkerCard(const TutAssets& a, Rectangle c, float s, float t);
void drawLureCard(const TutAssets& a, Rectangle c, float s, float t);
void drawRhythmCard(const TutAssets& a, Rectangle c, float s, float t);
void drawPenaltyCard(const TutAssets& a, Rectangle c, float s, float t);

bool RunTutorialScreen(bool startGameMode) {
    TutAssets a;
    a.serifFont = LoadCleanSerifFont(72);
    a.sansFont = LoadCleanSansFont(40);
    a.floorTex = loadTutTex("maze/assets/floor.png");
    a.wallTex = loadTutTex("maze/assets/wall.png");
    a.chestTex = loadTutTex("maze/assets/chest.png");
    a.exitTex = loadTutTex("maze/assets/exit.png");
    a.torchTex = loadTutTex("maze/assets/torch_sheet.png");
    a.bonesTex = loadTutTex("maze/assets/bones.png");
    a.playerWalkTex = loadTutTex("assets/player_sheet.png");
    a.playerRunTex = loadTutTex("assets/player_run_sheet.png");
    a.lureTex = loadTutTex("assets/lure.png");
    a.monsterTex = loadTutTex("monster/assets/monster_sheet.png");
    a.jumpscareTex = loadTutTex("monster/assets/jumpscare_1.png", TEXTURE_FILTER_POINT);
    a.bedroomTex = loadTutTex("penalty/assets/dungeon_center.png", TEXTURE_FILTER_POINT);
    a.hollowFaceTex = loadTutTex("penalty/assets/face_hollow.png");

    int page = 0;
    bool done = false;
    float t = 0.0f;

    while (!WindowShouldClose() && !done) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;
        t += dt;

        int w = GetRenderWidth();
        int h = GetRenderHeight();
        float sx = w / 1380.0f;
        float sy = h / 820.0f;
        float s = sx < sy ? sx : sy;
        if (s < 0.72f) s = 0.72f;
        if (s > 2.0f) s = 2.0f;

        Vector2 mouse = GetMousePosition();
        if (GetScreenWidth() > 0 && GetScreenHeight() > 0) {
            mouse.x *= (float)w / GetScreenWidth();
            mouse.y *= (float)h / GetScreenHeight();
        }

        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) ||
            (startGameMode && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)))) {
            done = true;
            continue;
        }
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) page = (page + 1) % PAGE_COUNT;
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) page = (page + PAGE_COUNT - 1) % PAGE_COUNT;
        if (IsKeyPressed(KEY_ONE)) page = 0;
        if (IsKeyPressed(KEY_TWO)) page = 1;
        if (IsKeyPressed(KEY_THREE)) page = 2;

        float marginX = (w - 1240.0f * s) * 0.5f;
        if (marginX < 36.0f * s) marginX = 36.0f * s;
        float contentW = w - marginX * 2.0f;
        float topY = 26.0f * s;

        float tabY = topY + 62.0f * s;
        float tabH = 40.0f * s;
        float tabGap = 14.0f * s;
        float tabW = (contentW - tabGap * 2.0f) / PAGE_COUNT;
        Rectangle tabs[PAGE_COUNT];
        for (int i = 0; i < PAGE_COUNT; i++) {
            tabs[i] = {marginX + i * (tabW + tabGap), tabY, tabW, tabH};
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, tabs[i])) {
                page = i;
            }
        }

        float navH = 44.0f * s;
        float navY = h - navH - 26.0f * s;
        float navW = 150.0f * s;
        Rectangle prevBtn = {marginX, navY, navW, navH};
        Rectangle nextBtn = {marginX + contentW - navW, navY, navW, navH};
        Rectangle backBtn = {(w - 200.0f * s) * 0.5f, navY, 200.0f * s, navH};

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (CheckCollisionPointRec(mouse, prevBtn)) page = (page + PAGE_COUNT - 1) % PAGE_COUNT;
            else if (CheckCollisionPointRec(mouse, nextBtn)) page = (page + 1) % PAGE_COUNT;
            else if (CheckCollisionPointRec(mouse, backBtn)) done = true;
        }

        float bodyY = tabY + tabH + 20.0f * s;
        float bodyH = navY - bodyY - 20.0f * s;

        BeginDrawing();
        ClearBackground(BLACK);

        drawCenteredText(a.serifFont.font, "HOW TO SURVIVE", w * 0.5f, topY, 40.0f * s, {245, 245, 248, 255}, 3.0f);

        float tabThick = 1.4f * s > 1.0f ? 1.4f * s : 1.0f;
        for (int i = 0; i < PAGE_COUNT; i++) {
            bool active = (i == page);
            bool hover = CheckCollisionPointRec(mouse, tabs[i]);
            Color bg = active ? Color{28, 28, 34, 255} : (hover ? Color{18, 18, 22, 255} : Color{8, 8, 10, 255});
            DrawRectangleRounded(tabs[i], 0.18f, 6, bg);
            drawBorder(tabs[i], 0.18f, 6, tabThick, active ? WHITE : Color{58, 58, 68, 255});
            drawCenteredText(a.sansFont.font, TAB_NAMES[i], tabs[i].x + tabs[i].width * 0.5f,
                             tabs[i].y + (tabH - 18.0f * s) * 0.5f, 18.0f * s,
                             active ? WHITE : Color{150, 150, 162, 255});
        }

        if (page == 0) {
            float gap = 18.0f * s;
            float cw = (contentW - gap * 2.0f) / 3.0f;
            drawMoveCard(a, {marginX, bodyY, cw, bodyH}, s, t);
            drawChestCard(a, {marginX + cw + gap, bodyY, cw, bodyH}, s, t);
            drawTimerCard(a, {marginX + (cw + gap) * 2.0f, bodyY, cw, bodyH}, s, t);
        } else if (page == 1) {
            float gap = 20.0f * s;
            float cw = (contentW - gap) * 0.5f;
            drawStalkerCard(a, {marginX, bodyY, cw, bodyH}, s, t);
            drawLureCard(a, {marginX + cw + gap, bodyY, cw, bodyH}, s, t);
        } else {
            float gap = 20.0f * s;
            float cw = (contentW - gap) * 0.5f;
            drawRhythmCard(a, {marginX, bodyY, cw, bodyH}, s, t);
            drawPenaltyCard(a, {marginX + cw + gap, bodyY, cw, bodyH}, s, t);
        }

        drawNavBtn(a.sansFont.font, prevBtn, "<  PREV", false, mouse, s);
        drawNavBtn(a.sansFont.font, backBtn, startGameMode ? "BEGIN  [ENTER]" : "BACK  [ESC]", true, mouse, s);
        drawNavBtn(a.sansFont.font, nextBtn, "NEXT  >", false, mouse, s);
        drawFadeOverlay(w, h, t < 0.4f ? 1.0f - (t / 0.4f) : 0.0f);
        EndDrawing();
    }

    freeTex(a.floorTex);
    freeTex(a.wallTex);
    freeTex(a.chestTex);
    freeTex(a.exitTex);
    freeTex(a.torchTex);
    freeTex(a.bonesTex);
    freeTex(a.playerWalkTex);
    freeTex(a.playerRunTex);
    freeTex(a.lureTex);
    freeTex(a.monsterTex);
    freeTex(a.jumpscareTex);
    freeTex(a.bedroomTex);
    freeTex(a.hollowFaceTex);
    a.serifFont.unload();
    a.sansFont.unload();

    return !WindowShouldClose();
}

string findTutFile(const char* path) {
    if (FileExists(path)) return path;
    string parent = string("../") + path;
    if (FileExists(parent.c_str())) return parent;
    return "";
}

Texture2D loadTutTex(const char* path, int filter) {
    string p = findTutFile(path);
    if (p.empty()) return Texture2D{};
    Texture2D tex = LoadTexture(p.c_str());
    if (tex.id > 0) SetTextureFilter(tex, filter);
    return tex;
}

void freeTex(Texture2D& tex) {
    if (tex.id > 0) UnloadTexture(tex);
    tex = Texture2D{};
}

void drawBorder(Rectangle rec, float roundness, int segs, float thick, Color col) {
#if defined(RAYLIB_VERSION_MAJOR) && ((RAYLIB_VERSION_MAJOR > 5) || (RAYLIB_VERSION_MAJOR == 5 && RAYLIB_VERSION_MINOR >= 5))
    DrawRectangleRoundedLinesEx(rec, roundness, segs, thick, col);
#else
    DrawRectangleRoundedLines(rec, roundness, segs, thick, col);
#endif
}

void drawCenteredText(Font font, const char* txt, float cx, float y, float size, Color col, float spacing) {
    Vector2 sz = MeasureTextEx(font, txt, size, spacing);
    DrawTextEx(font, txt, {cx - sz.x * 0.5f, y}, size, spacing, col);
}

void drawFullTex(Texture2D tex, Rectangle dst, Color tint) {
    if (tex.id == 0) return;
    Rectangle src = {0, 0, (float)tex.width, (float)tex.height};
    DrawTexturePro(tex, src, dst, {0, 0}, 0.0f, tint);
}

void drawSheet(Texture2D sheet, int cols, int rows, int col, int row, Rectangle dst, bool flipX, Color tint) {
    if (sheet.id == 0) return;
    float cw = (float)sheet.width / cols;
    float ch = (float)sheet.height / rows;
    Rectangle src = {col * cw, row * ch, flipX ? -cw : cw, ch};
    DrawTexturePro(sheet, src, dst, {0, 0}, 0.0f, tint);
}

void drawCard(Font font, Rectangle card, const char* title, float titleSize, float s) {
    float thick = 2.5f * s > 2.0f ? 2.5f * s : 2.0f;
    drawPixelBox(card, {8, 8, 12, 255}, {210, 205, 198, 225}, thick);
    drawCenteredText(font, title, card.x + card.width * 0.5f, card.y + 18.0f * s, titleSize, WHITE, 1.5f);
}

void drawCorridor(const TutAssets& a, Rectangle box, float tile) {
    int cols = (int)ceilf(box.width / tile);
    int rows = (int)ceilf(box.height / tile);
    for (int r = 0; r < rows; r++) {
        bool wall = (r == 0 || r == rows - 1);
        for (int c = 0; c < cols; c++) {
            drawFullTex(wall ? a.wallTex : a.floorTex, {box.x + c * tile, box.y + r * tile, tile, tile});
        }
    }
}

void drawKey(Font font, Rectangle rec, const char* label, float fontSize, bool lit, float s) {
    Color bg = lit ? Color{235, 235, 240, 255} : Color{22, 22, 28, 255};
    Color fg = lit ? Color{10, 10, 14, 255} : Color{225, 225, 232, 255};
    Color bdr = lit ? WHITE : Color{95, 95, 110, 255};
    float thick = 1.4f * s > 1.2f ? 1.4f * s : 1.2f;

    DrawRectangleRec({rec.x, rec.y + 3.0f * s, rec.width, rec.height}, {8, 8, 12, 255});
    DrawRectangleRec(rec, bg);
    DrawRectangleLinesEx(rec, thick > 2.0f ? thick : 2.0f, bdr);

    Vector2 sz = MeasureTextEx(font, label, fontSize, 0.8f);
    DrawTextEx(font, label, {rec.x + (rec.width - sz.x) * 0.5f, rec.y + (rec.height - sz.y) * 0.5f}, fontSize, 0.8f, fg);
}

void drawArrow(Vector2 from, Vector2 to, float thick, Color col) {
    DrawLineEx(from, to, thick, col);
    float ang = atan2f(to.y - from.y, to.x - from.x);
    float head = thick * 3.4f;
    Vector2 p1 = {to.x - cosf(ang - 0.52f) * head, to.y - sinf(ang - 0.52f) * head};
    Vector2 p2 = {to.x - cosf(ang + 0.52f) * head, to.y - sinf(ang + 0.52f) * head};
    DrawLineEx(to, p1, thick, col);
    DrawLineEx(to, p2, thick, col);
}

void drawNavBtn(Font font, Rectangle rec, const char* txt, bool primary, Vector2 mouse, float s) {
    bool hov = CheckCollisionPointRec(mouse, rec);
    Color bg = hov ? Color{235, 235, 240, 255} : (primary ? Color{26, 26, 32, 255} : Color{12, 12, 16, 255});
    Color bdr = hov ? WHITE : (primary ? Color{180, 180, 195, 255} : Color{75, 75, 88, 255});
    float thick = 1.4f * s > 1.2f ? 1.4f * s : 1.2f;

    DrawRectangleRec(rec, bg);
    DrawRectangleLinesEx(rec, thick > 2.0f ? thick : 2.0f, bdr);
    drawCenteredText(font, txt, rec.x + rec.width * 0.5f, rec.y + (rec.height - 17.0f * s) * 0.5f, 17.0f * s, hov ? BLACK : WHITE);
}

void drawMoveCard(const TutAssets& a, Rectangle c, float s, float t) {
    drawCard(a.serifFont.font, c, "MOVE & SPRINT", 23.0f * s, s);

    bool sprinting = (fmodf(t, 4.0f) >= 2.0f);
    float stageH = 148.0f * s;
    Rectangle stage = {c.x + 20.0f * s, c.y + 58.0f * s, c.width - 40.0f * s, stageH};
    DrawRectangleRec(stage, {6, 6, 9, 255});

    float tile = stageH * 0.5f;
    int cols = (int)ceilf(stage.width / tile);
    float scrollX = fmodf(t * (sprinting ? 150.0f : 75.0f) * s, tile);

    BeginScissorMode((int)stage.x, (int)stage.y, (int)stage.width, (int)stage.height);
    for (int r = 0; r < 2; r++) {
        for (int col = -1; col <= cols + 1; col++) {
            drawFullTex(r == 0 ? a.wallTex : a.floorTex, {stage.x + col * tile - scrollX, stage.y + r * tile, tile, tile});
        }
    }
    int torchF = (int)(t * 9.0f) % 4;
    drawSheet(a.torchTex, 4, 1, torchF, 0, {stage.x + stage.width * 0.5f - tile * 0.35f, stage.y + 4.0f * s, tile * 0.7f, tile * 0.7f});
    int pFrame = (int)(t * (sprinting ? 18.0f : 12.0f)) % 8;
    float pSz = tile * 0.96f;
    drawSheet(sprinting ? a.playerRunTex : a.playerWalkTex, 8, 3, pFrame, 2,
              {stage.x + stage.width * 0.5f - pSz * 0.5f, stage.y + tile * 0.85f, pSz, pSz});
    EndScissorMode();
    DrawRectangleLinesEx(stage, 1.2f * s, {70, 70, 82, 255});

    float stam = sprinting ? (1.0f - fmodf(t, 2.0f) * 0.45f) : (0.1f + fmodf(t, 2.0f) * 0.45f);
    if (stam < 0.05f) stam = 0.05f;
    if (stam > 1.0f) stam = 1.0f;

    Rectangle bar = {stage.x, stage.y + stageH + 14.0f * s, stage.width, 13.0f * s};
    DrawRectangleRounded(bar, 0.4f, 4, {24, 24, 32, 255});
    DrawRectangleRounded({bar.x, bar.y, bar.width * stam, bar.height}, 0.4f, 4,
                         sprinting ? Color{245, 200, 110, 255} : Color{185, 155, 95, 255});
    drawCenteredText(a.sansFont.font, sprinting ? "SPRINTING (DRAINING STAMINA)" : "WALKING (RECOVERING)",
                     c.x + c.width * 0.5f, bar.y + 18.0f * s, 14.0f * s,
                     sprinting ? Color{250, 210, 130, 255} : Color{180, 180, 195, 255});

    float kSz = 38.0f * s;
    float kGap = 6.0f * s;
    float keysY = bar.y + 58.0f * s;
    float cx = c.x + c.width * 0.34f;
    drawKey(a.sansFont.font, {cx - kSz * 0.5f, keysY, kSz, kSz}, "^", 18.0f * s, false, s);
    drawKey(a.sansFont.font, {cx - kSz * 1.5f - kGap, keysY + kSz + kGap, kSz, kSz}, "<", 18.0f * s, false, s);
    drawKey(a.sansFont.font, {cx - kSz * 0.5f, keysY + kSz + kGap, kSz, kSz}, "v", 18.0f * s, false, s);
    drawKey(a.sansFont.font, {cx + kSz * 0.5f + kGap, keysY + kSz + kGap, kSz, kSz}, ">", 18.0f * s, true, s);
    drawKey(a.sansFont.font, {c.x + c.width * 0.62f, keysY + kSz * 0.55f, 98.0f * s, kSz}, "SHIFT", 16.0f * s, sprinting, s);
    drawCenteredText(a.sansFont.font, "Arrow Keys to Move  |  Hold Shift to Run",
                     c.x + c.width * 0.5f, c.y + c.height - 42.0f * s, 15.0f * s, COL_SOFT);
}

void drawChestCard(const TutAssets& a, Rectangle c, float s, float t) {
    drawCard(a.serifFont.font, c, "CHESTS & EXIT", 23.0f * s, s);

    float flowY = c.y + 108.0f * s;
    float spr = 78.0f * s;
    float leftX = c.x + c.width * 0.24f;
    float rightX = c.x + c.width * 0.76f;

    drawFullTex(a.floorTex, {leftX - spr * 0.5f, flowY - spr * 0.5f, spr, spr});
    drawFullTex(a.chestTex, {leftX - spr * 0.42f, flowY - spr * 0.42f, spr * 0.84f, spr * 0.84f});
    DrawRectangleLinesEx({leftX - spr * 0.5f, flowY - spr * 0.5f, spr, spr}, 1.5f * s, {230, 190, 100, 220});
    drawCenteredText(a.sansFont.font, "ALL CHESTS", leftX, flowY + spr * 0.58f, 14.0f * s, COL_GOLD);

    drawArrow({leftX + spr * 0.62f, flowY}, {rightX - spr * 0.62f, flowY}, 3.0f * s, {220, 220, 230, 220});

    bool open = (fmodf(t, 3.4f) >= 1.7f);
    Rectangle exRec = {rightX - spr * 0.5f, flowY - spr * 0.5f, spr, spr};
    if (open) {
        drawFullTex(a.exitTex, exRec, {225, 255, 235, 255});
        DrawRectangleLinesEx(exRec, 2.0f * s, {110, 245, 200, 240});
        drawCenteredText(a.sansFont.font, "EXIT UNSEALED", rightX, flowY + spr * 0.58f, 14.0f * s, COL_GREEN);
    } else {
        drawFullTex(a.exitTex, exRec, {120, 72, 78, 255});
        DrawLineEx({exRec.x + 8 * s, exRec.y + 8 * s}, {exRec.x + spr - 8 * s, exRec.y + spr - 8 * s}, 4.0f * s, {45, 20, 24, 240});
        DrawLineEx({exRec.x + spr - 8 * s, exRec.y + 8 * s}, {exRec.x + 8 * s, exRec.y + spr - 8 * s}, 4.0f * s, {45, 20, 24, 240});
        DrawRectangleLinesEx(exRec, 2.0f * s, {200, 70, 75, 220});
        drawCenteredText(a.sansFont.font, "EXIT SEALED", rightX, flowY + spr * 0.58f, 14.0f * s, COL_RED);
    }

    float row2Y = flowY + 115.0f * s;
    drawCenteredText(a.sansFont.font, "10 GROWING LEVELS  (AUTO-SAVED TO data/level.json)",
                     c.x + c.width * 0.5f, row2Y, 14.0f * s, {175, 175, 190, 255});
    float miniSz = 30.0f * s;
    float mx = c.x + (c.width - (5 * miniSz + 4 * 8.0f * s)) * 0.5f;
    for (int i = 0; i < 5; i++) {
        Rectangle ms = {mx + i * (miniSz + 8.0f * s), row2Y + 28.0f * s, miniSz, miniSz};
        DrawRectangleRounded(ms, 0.2f, 4, {22, 22, 28, 255});
        drawFullTex(a.chestTex, {ms.x + 3 * s, ms.y + 3 * s, ms.width - 6 * s, ms.height - 6 * s});
    }
    drawCenteredText(a.sansFont.font, "1 chest on Lvl 1-2  ->  up to 5 on Lvl 9-10",
                     c.x + c.width * 0.5f, c.y + c.height - 42.0f * s, 15.0f * s, COL_SOFT);
}

void drawTimerCard(const TutAssets& a, Rectangle c, float s, float t) {
    drawCard(a.serifFont.font, c, "BEST TIMES (SPEEDRUN)", 22.0f * s, s);

    float clockY = c.y + 104.0f * s;
    float clockR = 34.0f * s;
    float clockCx = c.x + c.width * 0.25f;
    Color goldCol = {235, 200, 120, 255};

    DrawCircle((int)clockCx, (int)clockY, clockR, {18, 14, 20, 255});
    DrawCircleLines((int)clockCx, (int)clockY, clockR, goldCol);
    DrawLineEx({clockCx, clockY}, {clockCx, clockY - clockR * 0.58f}, 2.5f * s, WHITE);
    float ang = -1.57f + t * 1.1f;
    DrawLineEx({clockCx, clockY}, {clockCx + cosf(ang) * clockR * 0.7f, clockY + sinf(ang) * clockR * 0.7f}, 2.5f * s, goldCol);
    int demoSec = ((int)floorf(t)) % 60;
    drawCenteredText(a.sansFont.font, TextFormat("00:%02d", demoSec), clockCx, clockY + clockR + 10.0f * s, 17.0f * s, goldCol);

    drawArrow({clockCx + clockR + 12.0f * s, clockY}, {c.x + c.width * 0.54f, clockY}, 3.0f * s, goldCol);

    Rectangle bestBox = {c.x + c.width * 0.56f, clockY - 34.0f * s, c.width * 0.36f, 68.0f * s};
    drawPixelBox(bestBox, {14, 12, 18, 255}, goldCol, 2.0f);
    drawCenteredText(a.sansFont.font, "HIGH SCORE", bestBox.x + bestBox.width * 0.5f, bestBox.y + 12.0f * s, 13.0f * s, {215, 195, 155, 255});
    drawCenteredText(a.sansFont.font, "00:42", bestBox.x + bestBox.width * 0.5f, bestBox.y + 34.0f * s, 20.0f * s, goldCol);

    float utilY = c.y + 235.0f * s;
    drawKey(a.sansFont.font, {c.x + 26.0f * s, utilY, 64.0f * s, 32.0f * s}, "ESC", 14.0f * s, false, s);
    DrawTextEx(a.sansFont.font, "Pause / Exit Menu", {c.x + 102.0f * s, utilY + 7.0f * s}, 16.0f * s, 0.8f, COL_TEXT);
    drawKey(a.sansFont.font, {c.x + 26.0f * s, utilY + 44.0f * s, 64.0f * s, 32.0f * s}, "M / L", 14.0f * s, false, s);
    DrawTextEx(a.sansFont.font, "Mute Audio / Toggle Lantern", {c.x + 102.0f * s, utilY + 51.0f * s}, 16.0f * s, 0.8f, COL_TEXT);
    drawCenteredText(a.sansFont.font, "No time limit - best times save in data/highscores.json",
                     c.x + c.width * 0.5f, c.y + c.height - 42.0f * s, 14.0f * s, COL_SOFT);
}

void drawStalkerCard(const TutAssets& a, Rectangle c, float s, float t) {
    drawCard(a.serifFont.font, c, "THE STALKER: SIGHT & SOUND", 24.0f * s, s);

    Rectangle arena = {c.x + 26.0f * s, c.y + 62.0f * s, c.width - 52.0f * s, c.height - 170.0f * s};
    float tile = 54.0f * s;

    BeginScissorMode((int)arena.x, (int)arena.y, (int)arena.width, (int)arena.height);
    drawCorridor(a, arena, tile);

    Vector2 mPos = {arena.x + arena.width * 0.54f, arena.y + arena.height * 0.52f};
    float coneR = arena.width * 0.42f;
    float halfRad = 65.0f * (3.14159265f / 180.0f);
    Vector2 prev = {mPos.x + cosf(-halfRad) * coneR, mPos.y + sinf(-halfRad) * coneR};
    for (int i = 1; i <= 18; i++) {
        float ang = -halfRad + (2.0f * halfRad) * (i / 18.0f);
        Vector2 cur = {mPos.x + cosf(ang) * coneR, mPos.y + sinf(ang) * coneR};
        DrawTriangle(mPos, cur, prev, {240, 185, 65, 45});
        DrawLineEx(prev, cur, 2.0f * s, {245, 195, 75, 190});
        prev = cur;
    }

    DrawCircleLines((int)mPos.x, (int)mPos.y, tile * 1.15f, {255, 155, 75, 195});
    DrawCircleLines((int)mPos.x, (int)mPos.y, tile * 1.95f, {235, 75, 75, 180});

    float mSz = 68.0f * s;
    float pSz = 56.0f * s;
    drawSheet(a.monsterTex, 8, 3, (int)(t * 10.0f) % 8, 2, {mPos.x - mSz * 0.5f, mPos.y - mSz * 0.55f, mSz, mSz});
    Vector2 pPos = {arena.x + arena.width * 0.16f, mPos.y};
    drawSheet(a.playerWalkTex, 8, 3, (int)(t * 9.0f) % 8, 2, {pPos.x - pSz * 0.5f, pPos.y - pSz * 0.55f, pSz, pSz}, true);
    drawCenteredText(a.sansFont.font, "SAFE (WALK)", pPos.x, pPos.y + pSz * 0.5f, 13.0f * s, {130, 235, 165, 255});
    drawCenteredText(a.sansFont.font, "VISION CONE", mPos.x + coneR * 0.55f, mPos.y - 10.0f * s, 14.0f * s, {250, 210, 105, 255});
    EndScissorMode();
    DrawRectangleLinesEx(arena, 1.3f * s, {70, 70, 82, 255});

    float legY = arena.y + arena.height + 18.0f * s;
    DrawCircle((int)(arena.x + 10 * s), (int)(legY + 8 * s), 6 * s, {245, 195, 75, 255});
    DrawTextEx(a.sansFont.font, "130 deg Forward Sight - triggers CHASE", {arena.x + 26 * s, legY}, 15.0f * s, 0.8f, {220, 220, 230, 255});
    DrawCircle((int)(arena.x + 10 * s), (int)(legY + 34 * s), 6 * s, {235, 85, 80, 255});
    DrawTextEx(a.sansFont.font, "Walk quietly behind it - Sprinting alerts it from further back!",
               {arena.x + 26 * s, legY + 26 * s}, 15.0f * s, 0.8f, {220, 220, 230, 255});
    DrawTextEx(a.sansFont.font, "Listen for stereo footsteps & heartbeat when it gets close.",
               {arena.x + 26 * s, legY + 52 * s}, 14.0f * s, 0.8f, COL_MUTED);
}

void drawLureCard(const TutAssets& a, Rectangle c, float s, float t) {
    drawCard(a.serifFont.font, c, "SPACEBAR LURE (5.0s DECOY)", 24.0f * s, s);

    Rectangle arena = {c.x + 26.0f * s, c.y + 62.0f * s, c.width - 52.0f * s, c.height - 170.0f * s};
    float tile = 54.0f * s;

    BeginScissorMode((int)arena.x, (int)arena.y, (int)arena.width, (int)arena.height);
    drawCorridor(a, arena, tile);

    Vector2 lurePos = {arena.x + arena.width * 0.78f, arena.y + arena.height * 0.52f};
    for (int w = 0; w < 3; w++) {
        float ph = fmodf(t * 1.25f + w * 0.333f, 1.0f);
        float rad = tile * (0.35f + ph * 2.1f);
        DrawCircleLines((int)lurePos.x, (int)lurePos.y, rad, {130, 230, 245, (unsigned char)((1.0f - ph) * 210.0f)});
    }
    float lSz = 48.0f * s;
    drawFullTex(a.lureTex, {lurePos.x - lSz * 0.5f, lurePos.y - lSz * 0.5f, lSz, lSz});

    float cyc = fmodf(t * 0.35f, 1.0f);
    float mx = arena.x + arena.width * (0.14f + 0.54f * cyc);
    Vector2 survPos = {arena.x + arena.width * 0.42f, lurePos.y - 26.0f * s};
    float pSz = 56.0f * s;
    float mSz = 68.0f * s;
    drawSheet(a.playerRunTex, 8, 3, (int)(t * 16.0f) % 8, 2, {survPos.x - pSz * 0.5f, survPos.y - pSz * 0.5f, pSz, pSz}, true);
    drawSheet(a.monsterTex, 8, 3, (int)(t * 13.0f) % 8, 2, {mx - mSz * 0.5f, lurePos.y - mSz * 0.45f, mSz, mSz});
    drawCenteredText(a.sansFont.font, "SKIPS YOU -> GOES TO LURE",
                     arena.x + arena.width * 0.48f, arena.y + 14.0f * s, 14.0f * s, COL_CYAN);
    EndScissorMode();
    DrawRectangleLinesEx(arena, 1.3f * s, {70, 70, 82, 255});

    float legY = arena.y + arena.height + 20.0f * s;
    drawKey(a.sansFont.font, {arena.x, legY + 4.0f * s, 108.0f * s, 38.0f * s}, "SPACE", 16.0f * s, true, s);
    DrawTextEx(a.sansFont.font, "Drops bell on your tile for 5.0 seconds.",
               {arena.x + 122.0f * s, legY + 2.0f * s}, 16.0f * s, 0.8f, WHITE);
    DrawTextEx(a.sansFont.font, "Overrides CHASE & holds the Stalker away so you can escape!",
               {arena.x + 122.0f * s, legY + 28.0f * s}, 14.5f * s, 0.8f, {175, 195, 205, 255});
}

void drawRhythmCard(const TutAssets& a, Rectangle c, float s, float t) {
    drawCard(a.serifFont.font, c, "RHYTHM RITUAL (CHESTS)", 24.0f * s, s);

    Rectangle hwy = {c.x + 56.0f * s, c.y + 62.0f * s, c.width - 112.0f * s, c.height - 150.0f * s};
    DrawRectangleRec(hwy, {6, 6, 9, 255});
    float lw = hwy.width / 4.0f;
    float keyH = 42.0f * s;
    float hitY = hwy.y + hwy.height - keyH * 0.80f;
    Color laneCols[4] = {{140, 34, 46, 75}, {95, 48, 125, 75}, {34, 105, 88, 75}, {160, 98, 38, 75}};
    const char* laneLbls[4] = {"D / 1", "F / 2", "J / 3", "K / 4"};

    BeginScissorMode((int)hwy.x, (int)hwy.y, (int)hwy.width, (int)hwy.height);
    for (int i = 0; i < 4; i++) {
        float lx = hwy.x + i * lw;
        DrawRectangleRec({lx, hwy.y, lw, hwy.height}, laneCols[i]);
        DrawLineEx({lx, hwy.y}, {lx, hwy.y + hwy.height}, 1.0f, {55, 52, 62, 210});
    }
    // Target band + hit line centered straight through the keycap receptors
    DrawRectangleRec({hwy.x, hitY - keyH * 0.5f, hwy.width, keyH}, {245, 225, 175, 26});
    DrawLineEx({hwy.x, hitY}, {hwy.x + hwy.width, hitY}, 3.0f * s, {245, 225, 175, 240});

    for (int i = 0; i < 4; i++) {
        float lx = hwy.x + i * lw;
        float fall = fmodf(t * 0.55f + i * 0.27f, 1.0f);
        float ny = hwy.y + fall * (hitY - hwy.y + keyH * 0.6f);
        bool isHoldDemo = (i == 1); // Lane 2 (F / 2) demonstrates a HOLD note!
        float tailH = isHoldDemo ? 78.0f * s : 0.0f;
        bool holdingDemo = isHoldDemo && (ny >= hitY) && (ny - tailH <= hitY + keyH * 0.25f);
        float drawY = holdingDemo ? hitY : ny;
        bool lit = (fabsf(ny - hitY) <= keyH * 0.60f) || holdingDemo;

        if (isHoldDemo) {
            float barTop = drawY - tailH;
            if (barTop < hwy.y) barTop = hwy.y;
            if (drawY > barTop) {
                float barW = lw * 0.28f;
                Rectangle tailRec = {lx + (lw - barW) * 0.5f, barTop, barW, drawY - barTop};
                DrawRectangleRec(tailRec, holdingDemo ? Color{250, 224, 130, 230} : Color{215, 165, 95, 185});
                DrawRectangleLinesEx(tailRec, 2.0f, holdingDemo ? WHITE : Color{245, 220, 170, 220});
            }
        }

        drawKey(a.sansFont.font, {lx + 6.0f * s, hitY - keyH * 0.5f, lw - 12.0f * s, keyH}, laneLbls[i], 14.0f * s, lit, s);

        float nSz = lw * 0.42f;
        drawFullTex(a.bonesTex, {lx + (lw - nSz) * 0.5f, drawY - nSz * 0.34f, nSz, nSz * 0.68f},
                    holdingDemo ? Color{255, 238, 175, 255} : WHITE);
    }
    EndScissorMode();
    DrawRectangleLinesEx(hwy, 2.0f, {165, 135, 110, 220});

    drawCenteredText(a.sansFont.font, "Press ON the letter box! HOLD keys through golden tails for +2 bonus.",
                     c.x + c.width * 0.5f, hwy.y + hwy.height + 16.0f * s, 14.5f * s, COL_TEXT);
    drawCenteredText(a.sansFont.font, "Hit 50% to unlock the chest. Failing alerts the Stalker.",
                     c.x + c.width * 0.5f, hwy.y + hwy.height + 42.0f * s, 14.0f * s, {195, 165, 165, 255});
}

void drawPenaltyCard(const TutAssets& a, Rectangle c, float s, float t) {
    drawCard(a.serifFont.font, c, "NIGHT WATCH PENALTY", 24.0f * s, s);

    Rectangle room = {c.x + 26.0f * s, c.y + 62.0f * s, c.width - 52.0f * s, c.height - 185.0f * s};
    drawFullTex(a.bedroomTex, room, {145, 145, 155, 255});
    float pulse = 0.5f + 0.5f * sinf(t * 3.0f);
    float fSz = room.height * 0.48f;
    drawFullTex(a.hollowFaceTex, {room.x + room.width * 0.5f - fSz * 0.5f, room.y + room.height * 0.24f, fSz, fSz},
                {235, 235, 245, (unsigned char)(135 + 115 * pulse)});
    Vector2 beam = {room.x + room.width * (0.5f + 0.16f * sinf(t * 2.1f)), room.y + room.height * 0.48f};
    DrawCircleLines((int)beam.x, (int)beam.y, 46.0f * s, {255, 245, 200, 185});
    DrawRectangleLinesEx(room, 1.3f * s, {75, 75, 88, 255});

    float capY = room.y + room.height + 14.0f * s;
    drawKey(a.sansFont.font, {room.x, capY, 106.0f * s, 32.0f * s}, "W A S D", 14.0f * s, false, s);
    DrawTextEx(a.sansFont.font, "Check Left Corridor, Iron Grate, Right Catacomb & Rear Alcove",
               {room.x + 118.0f * s, capY + 7.0f * s}, 14.0f * s, 0.7f, COL_TEXT);
    drawKey(a.sansFont.font, {room.x, capY + 42.0f * s, 106.0f * s, 32.0f * s}, "L-CLICK", 14.0f * s, pulse > 0.7f, s);
    DrawTextEx(a.sansFont.font, "Flash intruders away - survive 12AM to 6AM to learn the truth!",
               {room.x + 118.0f * s, capY + 49.0f * s}, 14.0f * s, 0.7f, COL_TEXT);
}

// =============================================================================
// Per-section tutorials (shown just before each mechanic on every New Game)
// =============================================================================

bool RunSectionTutorial(TutorialSection section) {
    TutAssets a;
    a.serifFont = LoadCleanSerifFont(72);
    a.sansFont = LoadCleanSansFont(40);
    a.floorTex = loadTutTex("maze/assets/floor.png");
    a.wallTex = loadTutTex("maze/assets/wall.png");
    a.chestTex = loadTutTex("maze/assets/chest.png");
    a.exitTex = loadTutTex("maze/assets/exit.png");
    a.torchTex = loadTutTex("maze/assets/torch_sheet.png");
    a.bonesTex = loadTutTex("maze/assets/bones.png");
    a.playerWalkTex = loadTutTex("assets/player_sheet.png");
    a.playerRunTex = loadTutTex("assets/player_run_sheet.png");
    a.lureTex = loadTutTex("assets/lure.png");
    a.monsterTex = loadTutTex("monster/assets/monster_sheet.png");
    a.jumpscareTex = loadTutTex("monster/assets/jumpscare_1.png", TEXTURE_FILTER_POINT);
    a.bedroomTex = loadTutTex("penalty/assets/dungeon_center.png", TEXTURE_FILTER_POINT);
    a.hollowFaceTex = loadTutTex("penalty/assets/face_hollow.png");

    int mazePage = 0; // Maze section has 2 pages: Movement/Chests/Clock & Stalker/Lures
    bool done = false;
    float t = 0.0f;

    const char* heading = (section == TutorialSection::MAZE) ? "THE LABYRINTH - HOW TO SURVIVE"
                        : (section == TutorialSection::RHYTHM) ? "CHEST RITUAL - RHYTHM GUIDE"
                        : "NIGHT WATCH PENALTY - SURVIVE";
    const char* beginLabel = (section == TutorialSection::MAZE) ? "ENTER MAZE  [ENTER]"
                           : (section == TutorialSection::RHYTHM) ? "START RITUAL  [ENTER]"
                           : "FACE PENALTY  [ENTER]";

    while (!WindowShouldClose() && !done) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;
        t += dt;

        int w = GetRenderWidth();
        int h = GetRenderHeight();
        float sx = w / 1380.0f;
        float sy = h / 820.0f;
        float s = sx < sy ? sx : sy;
        if (s < 0.72f) s = 0.72f;
        if (s > 2.0f) s = 2.0f;

        Vector2 mouse = GetMousePosition();
        if (GetScreenWidth() > 0 && GetScreenHeight() > 0) {
            mouse.x *= (float)w / GetScreenWidth();
            mouse.y *= (float)h / GetScreenHeight();
        }

        if (section == TutorialSection::MAZE) {
            if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) mazePage = 1;
            if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) mazePage = 0;
        }
        // Short delay prevents a key held from the chest prompt from skipping the tutorial immediately
        if (t > 0.35f && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ESCAPE))) {
            if (section == TutorialSection::MAZE && mazePage == 0 && !IsKeyPressed(KEY_ESCAPE)) {
                mazePage = 1;
            } else {
                done = true;
                continue;
            }
        }

        float marginX = (w - 1180.0f * s) * 0.5f;
        if (marginX < 40.0f * s) marginX = 40.0f * s;
        float contentW = w - marginX * 2.0f;
        float topY = 28.0f * s;
        float bodyY = topY + 72.0f * s;
        float navH = 46.0f * s;
        float navY = h - navH - 28.0f * s;
        float bodyH = navY - bodyY - 22.0f * s;

        Rectangle mainBtn = {(w - 260.0f * s) * 0.5f, navY, 260.0f * s, navH};
        Rectangle prevBtn = {marginX, navY, 140.0f * s, navH};
        Rectangle nextBtn = {marginX + contentW - 140.0f * s, navY, 140.0f * s, navH};

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (section == TutorialSection::MAZE && CheckCollisionPointRec(mouse, prevBtn)) {
                mazePage = 0;
            } else if (section == TutorialSection::MAZE && CheckCollisionPointRec(mouse, nextBtn)) {
                mazePage = 1;
            } else if (CheckCollisionPointRec(mouse, mainBtn)) {
                done = true;
                continue;
            }
        }

        BeginDrawing();
        ClearBackground(BLACK);

        drawCenteredText(a.serifFont.font, heading, w * 0.5f, topY, 34.0f * s, {245, 240, 232, 255}, 2.4f);

        if (section == TutorialSection::MAZE) {
            if (mazePage == 0) {
                float gap = 18.0f * s;
                float cw = (contentW - gap * 2.0f) / 3.0f;
                drawMoveCard(a, {marginX, bodyY, cw, bodyH}, s, t);
                drawChestCard(a, {marginX + cw + gap, bodyY, cw, bodyH}, s, t);
                drawTimerCard(a, {marginX + (cw + gap) * 2.0f, bodyY, cw, bodyH}, s, t);
            } else {
                float gap = 20.0f * s;
                float cw = (contentW - gap) * 0.5f;
                drawStalkerCard(a, {marginX, bodyY, cw, bodyH}, s, t);
                drawLureCard(a, {marginX + cw + gap, bodyY, cw, bodyH}, s, t);
            }
            drawNavBtn(a.sansFont.font, prevBtn, "<  BASICS", false, mouse, s);
            drawNavBtn(a.sansFont.font, nextBtn, "STALKER  >", false, mouse, s);
        } else if (section == TutorialSection::RHYTHM) {
            float cw = contentW * 0.68f;
            drawRhythmCard(a, {(w - cw) * 0.5f, bodyY, cw, bodyH}, s, t);
        } else {
            float cw = contentW * 0.72f;
            drawPenaltyCard(a, {(w - cw) * 0.5f, bodyY, cw, bodyH}, s, t);
        }

        drawNavBtn(a.sansFont.font, mainBtn, beginLabel, true, mouse, s);
        drawFadeOverlay(w, h, t < 0.4f ? 1.0f - (t / 0.4f) : 0.0f);
        EndDrawing();
    }

    freeTex(a.floorTex);
    freeTex(a.wallTex);
    freeTex(a.chestTex);
    freeTex(a.exitTex);
    freeTex(a.torchTex);
    freeTex(a.bonesTex);
    freeTex(a.playerWalkTex);
    freeTex(a.playerRunTex);
    freeTex(a.lureTex);
    freeTex(a.monsterTex);
    freeTex(a.jumpscareTex);
    freeTex(a.bedroomTex);
    freeTex(a.hollowFaceTex);
    a.serifFont.unload();
    a.sansFont.unload();

    return !WindowShouldClose();
}
