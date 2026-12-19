#include "tutorial.hpp"
#include "ui_fonts.hpp"
#include "raylib.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace {

std::string ResolveTutPath(const char* path) {
    if (FileExists(path)) return path;
    std::string parent = std::string("../") + path;
    if (FileExists(parent.c_str())) return parent;
    return "";
}

Texture2D LoadTutTex(const char* path, int filter = TEXTURE_FILTER_POINT) {
    std::string p = ResolveTutPath(path);
    if (p.empty()) return Texture2D{};
    Texture2D t = LoadTexture(p.c_str());
    if (t.id > 0) SetTextureFilter(t, filter);
    return t;
}

void DrawRoundedBorder(Rectangle rec, float roundness, int segs, float thick, Color col) {
#if defined(RAYLIB_VERSION_MAJOR) && ((RAYLIB_VERSION_MAJOR > 5) || (RAYLIB_VERSION_MAJOR == 5 && RAYLIB_VERSION_MINOR >= 5))
    DrawRectangleRoundedLinesEx(rec, roundness, segs, thick, col);
#else
    DrawRectangleRoundedLines(rec, roundness, segs, thick, col);
#endif
}

void DrawTxtCentered(Font font, const char* txt, float cx, float y, float size, Color col, float spacing = 1.0f) {
    Vector2 m = MeasureTextEx(font, txt, size, spacing);
    DrawTextEx(font, txt, {cx - m.x * 0.5f, y}, size, spacing, col);
}

void DrawKeycap(Font font, Rectangle rec, const char* label, float fontSize, bool lit, float s) {
    Color bg = lit ? Color{235, 235, 240, 255} : Color{22, 22, 28, 255};
    Color fg = lit ? Color{10, 10, 14, 255} : Color{225, 225, 232, 255};
    Color bdr = lit ? WHITE : Color{95, 95, 110, 255};
    // Subtle 3D key depth shadow
    DrawRectangleRounded(Rectangle{rec.x, rec.y + 3.0f * s, rec.width, rec.height}, 0.24f, 6, Color{8, 8, 12, 255});
    DrawRectangleRounded(rec, 0.24f, 6, bg);
    DrawRoundedBorder(rec, 0.24f, 6, std::max(1.2f, 1.4f * s), bdr);
    Vector2 m = MeasureTextEx(font, label, fontSize, 0.8f);
    DrawTextEx(font, label, {rec.x + (rec.width - m.x) * 0.5f, rec.y + (rec.height - m.y) * 0.5f}, fontSize, 0.8f, fg);
}

void DrawArrow(Vector2 from, Vector2 to, float thick, Color col) {
    DrawLineEx(from, to, thick, col);
    float ang = std::atan2(to.y - from.y, to.x - from.x);
    float head = thick * 3.4f;
    Vector2 p1{to.x - std::cos(ang - 0.52f) * head, to.y - std::sin(ang - 0.52f) * head};
    Vector2 p2{to.x - std::cos(ang + 0.52f) * head, to.y - std::sin(ang + 0.52f) * head};
    DrawLineEx(to, p1, thick, col);
    DrawLineEx(to, p2, thick, col);
}

void DrawSheetFrame(Texture2D sheet, int cols, int rows, int col, int row, Rectangle dst, bool flipX = false, Color tint = WHITE) {
    if (sheet.id == 0) return;
    float cw = static_cast<float>(sheet.width) / cols;
    float ch = static_cast<float>(sheet.height) / rows;
    Rectangle src{col * cw, row * ch, flipX ? -cw : cw, ch};
    DrawTexturePro(sheet, src, dst, {0, 0}, 0.0f, tint);
}

void DrawTexFull(Texture2D tex, Rectangle dst, Color tint = WHITE) {
    if (tex.id == 0) return;
    Rectangle src{0, 0, static_cast<float>(tex.width), static_cast<float>(tex.height)};
    DrawTexturePro(tex, src, dst, {0, 0}, 0.0f, tint);
}

} // namespace

bool RunTutorialScreen(bool startGameMode) {
    CleanFont serifFont = LoadCleanSerifFont(72);
    CleanFont sansFont = LoadCleanSansFont(40);

    // Load actual in-game sprites so every mechanic is demonstrated visually!
    Texture2D floorTex      = LoadTutTex("maze/assets/floor.png");
    Texture2D wallTex       = LoadTutTex("maze/assets/wall.png");
    Texture2D chestTex      = LoadTutTex("maze/assets/chest.png");
    Texture2D exitTex       = LoadTutTex("maze/assets/exit.png");
    Texture2D torchTex      = LoadTutTex("maze/assets/torch_sheet.png");
    Texture2D bonesTex      = LoadTutTex("maze/assets/bones.png");
    Texture2D playerWalkTex = LoadTutTex("assets/player_sheet.png");
    Texture2D playerRunTex  = LoadTutTex("assets/player_run_sheet.png");
    Texture2D lureTex       = LoadTutTex("assets/lure.png");
    Texture2D monsterTex    = LoadTutTex("monster/assets/monster_sheet.png");
    Texture2D jumpscareTex  = LoadTutTex("monster/assets/jumpscare_1.png", TEXTURE_FILTER_BILINEAR);
    Texture2D bedroomTex    = LoadTutTex("penalty/assets/dungeon_center.png", TEXTURE_FILTER_BILINEAR);
    Texture2D hollowFaceTex = LoadTutTex("penalty/assets/face_hollow.png");

    int page = 0; // 0 = Maze & Controls, 1 = Stalker & Lures, 2 = Rhythm & Penalty
    constexpr int PAGE_COUNT = 3;
    const std::array<const char*, PAGE_COUNT> tabLabels = {
        "1. MAZE & SURVIVAL",
        "2. STALKER & LURES",
        "3. RITUAL & PENALTY"
    };

    bool done = false;
    float animT = 0.0f;

    while (!WindowShouldClose() && !done) {
        float dt = std::min(GetFrameTime(), 0.05f);
        animT += dt;

        int viewW = GetRenderWidth();
        int viewH = GetRenderHeight();
        float s = std::clamp(std::min(viewW / 1380.0f, viewH / 820.0f), 0.72f, 2.0f);

        Vector2 mousePos = GetMousePosition();
        if (GetScreenWidth() > 0 && GetScreenHeight() > 0) {
            mousePos.x *= static_cast<float>(viewW) / static_cast<float>(GetScreenWidth());
            mousePos.y *= static_cast<float>(viewH) / static_cast<float>(GetScreenHeight());
        }

        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)
            || (startGameMode && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)))) {
            done = true;
            continue;
        }
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
            page = (page + 1) % PAGE_COUNT;
        }
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
            page = (page + PAGE_COUNT - 1) % PAGE_COUNT;
        }
        if (IsKeyPressed(KEY_ONE)) page = 0;
        if (IsKeyPressed(KEY_TWO)) page = 1;
        if (IsKeyPressed(KEY_THREE)) page = 2;

        float marginX = std::max(36.0f * s, (viewW - 1240.0f * s) * 0.5f);
        float contentW = viewW - marginX * 2.0f;
        float topY = 26.0f * s;

        // Top tab bar rects
        float tabY = topY + 62.0f * s;
        float tabH = 40.0f * s;
        float tabGap = 14.0f * s;
        float tabW = (contentW - tabGap * 2.0f) / 3.0f;
        std::array<Rectangle, 3> tabRects{};
        for (int i = 0; i < 3; ++i) {
            tabRects[i] = {marginX + i * (tabW + tabGap), tabY, tabW, tabH};
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mousePos, tabRects[i])) {
                page = i;
            }
        }

        // Bottom navigation bar rects
        float navH = 44.0f * s;
        float navY = viewH - navH - 26.0f * s;
        float navBtnW = 150.0f * s;
        Rectangle prevBtn{marginX, navY, navBtnW, navH};
        Rectangle nextBtn{marginX + contentW - navBtnW, navY, navBtnW, navH};
        Rectangle backBtn{(viewW - 200.0f * s) * 0.5f, navY, 200.0f * s, navH};

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (CheckCollisionPointRec(mousePos, prevBtn)) page = (page + PAGE_COUNT - 1) % PAGE_COUNT;
            else if (CheckCollisionPointRec(mousePos, nextBtn)) page = (page + 1) % PAGE_COUNT;
            else if (CheckCollisionPointRec(mousePos, backBtn)) done = true;
        }

        // Main panel area
        float bodyY = tabY + tabH + 20.0f * s;
        float bodyH = navY - bodyY - 20.0f * s;

        BeginDrawing();
        ClearBackground(BLACK);

        // Header
        DrawTxtCentered(serifFont.font, "HOW TO SURVIVE", viewW * 0.5f, topY, 40.0f * s, Color{245, 245, 248, 255}, 3.0f);

        // Tabs
        for (int i = 0; i < PAGE_COUNT; ++i) {
            bool active = (i == page);
            bool hover = CheckCollisionPointRec(mousePos, tabRects[i]);
            DrawRectangleRounded(tabRects[i], 0.18f, 6, active ? Color{28, 28, 34, 255} : (hover ? Color{18, 18, 22, 255} : Color{8, 8, 10, 255}));
            DrawRoundedBorder(tabRects[i], 0.18f, 6, std::max(1.0f, 1.4f * s), active ? WHITE : Color{58, 58, 68, 255});
            DrawTxtCentered(sansFont.font, tabLabels[i], tabRects[i].x + tabRects[i].width * 0.5f, tabRects[i].y + (tabH - 18.0f * s) * 0.5f, 18.0f * s, active ? WHITE : Color{150, 150, 162, 255});
        }

        // =====================================================================
        // PAGE 1: MAZE, MOVEMENT, STAMINA, CHESTS & PERIMETER EXIT
        // =====================================================================
        if (page == 0) {
            float cardGap = 18.0f * s;
            float cardW = (contentW - cardGap * 2.0f) / 3.0f;

            // --- CARD 1: MOVE & SPRINT (Animated Sprite Diorama!) ---
            Rectangle c1{marginX, bodyY, cardW, bodyH};
            DrawRectangleRounded(c1, 0.08f, 6, Color{10, 10, 14, 255});
            DrawRoundedBorder(c1, 0.08f, 6, std::max(1.0f, 1.3f * s), Color{55, 55, 65, 255});
            DrawTxtCentered(serifFont.font, "MOVE & SPRINT", c1.x + cardW * 0.5f, c1.y + 18.0f * s, 23.0f * s, WHITE, 1.5f);

            // Live mini floor corridor with alternating Walk -> Sprint animation!
            bool demoSprint = (std::fmod(animT, 4.0f) >= 2.0f);
            float stageH = 148.0f * s;
            Rectangle stage1{c1.x + 20.0f * s, c1.y + 58.0f * s, cardW - 40.0f * s, stageH};
            DrawRectangleRec(stage1, Color{6, 6, 9, 255});
            float tile = stageH * 0.5f;
            int nCols = static_cast<int>(std::ceil(stage1.width / tile));
            BeginScissorMode(static_cast<int>(stage1.x), static_cast<int>(stage1.y), static_cast<int>(stage1.width), static_cast<int>(stage1.height));
            float scrollX = std::fmod(animT * (demoSprint ? 150.0f : 75.0f) * s, tile);
            for (int r = 0; r < 2; ++r) {
                for (int c = -1; c <= nCols + 1; ++c) {
                    Rectangle td{stage1.x + c * tile - scrollX, stage1.y + r * tile, tile, tile};
                    DrawTexFull(r == 0 ? wallTex : floorTex, td);
                }
            }
            // Flickering torch on top wall
            int torchF = static_cast<int>(animT * 9.0f) % 4;
            DrawSheetFrame(torchTex, 4, 1, torchF, 0, Rectangle{stage1.x + stage1.width * 0.5f - tile * 0.35f, stage1.y + 4.0f * s, tile * 0.7f, tile * 0.7f});
            // Animated survivor walking/running right
            int pFrame = static_cast<int>(animT * (demoSprint ? 18.0f : 12.0f)) % 8;
            float pSz = tile * 0.96f;
            DrawSheetFrame(
                demoSprint ? playerRunTex : playerWalkTex, 8, 3, pFrame, 2,
                Rectangle{stage1.x + stage1.width * 0.5f - pSz * 0.5f, stage1.y + tile * 0.85f, pSz, pSz}
            );
            EndScissorMode();
            DrawRectangleLinesEx(stage1, 1.2f * s, Color{70, 70, 82, 255});

            // Live animated Stamina Bar right under the diorama
            float stamVal = demoSprint ? (1.0f - std::fmod(animT, 2.0f) * 0.45f) : (0.1f + std::fmod(animT, 2.0f) * 0.45f);
            Rectangle sBar{stage1.x, stage1.y + stageH + 14.0f * s, stage1.width, 13.0f * s};
            DrawRectangleRounded(sBar, 0.4f, 4, Color{24, 24, 32, 255});
            DrawRectangleRounded(Rectangle{sBar.x, sBar.y, sBar.width * std::clamp(stamVal, 0.05f, 1.0f), sBar.height}, 0.4f, 4,
                                 demoSprint ? Color{245, 200, 110, 255} : Color{185, 155, 95, 255});
            DrawTxtCentered(sansFont.font, demoSprint ? "SPRINTING (DRAINING STAMINA)" : "WALKING (RECOVERING)",
                            c1.x + cardW * 0.5f, sBar.y + 18.0f * s, 14.0f * s, demoSprint ? Color{250, 210, 130, 255} : Color{180, 180, 195, 255});

            // Visual Arrow Key cluster + SHIFT keycap
            float kSz = 38.0f * s;
            float kGap = 6.0f * s;
            float keysTop = sBar.y + 58.0f * s;
            float clusterCx = c1.x + cardW * 0.34f;
            DrawKeycap(sansFont.font, {clusterCx - kSz * 0.5f, keysTop, kSz, kSz}, "^", 18.0f * s, false, s);
            DrawKeycap(sansFont.font, {clusterCx - kSz * 1.5f - kGap, keysTop + kSz + kGap, kSz, kSz}, "<", 18.0f * s, false, s);
            DrawKeycap(sansFont.font, {clusterCx - kSz * 0.5f, keysTop + kSz + kGap, kSz, kSz}, "v", 18.0f * s, false, s);
            DrawKeycap(sansFont.font, {clusterCx + kSz * 0.5f + kGap, keysTop + kSz + kGap, kSz, kSz}, ">", 18.0f * s, true, s);

            DrawKeycap(sansFont.font, {c1.x + cardW * 0.62f, keysTop + kSz * 0.55f, 98.0f * s, kSz}, "SHIFT", 16.0f * s, demoSprint, s);

            DrawTxtCentered(sansFont.font, "Arrow Keys to Move  |  Hold Shift to Run", c1.x + cardW * 0.5f, c1.y + bodyH - 42.0f * s, 15.0f * s, Color{205, 205, 215, 255});

            // --- CARD 2: CHESTS & PERIMETER EXIT ---
            Rectangle c2{marginX + cardW + cardGap, bodyY, cardW, bodyH};
            DrawRectangleRounded(c2, 0.08f, 6, Color{10, 10, 14, 255});
            DrawRoundedBorder(c2, 0.08f, 6, std::max(1.0f, 1.3f * s), Color{55, 55, 65, 255});
            DrawTxtCentered(serifFont.font, "CHESTS & EXIT", c2.x + cardW * 0.5f, c2.y + 18.0f * s, 23.0f * s, WHITE, 1.5f);

            float flowY = c2.y + 108.0f * s;
            float spr = 78.0f * s;
            float leftX = c2.x + cardW * 0.24f;
            float rightX = c2.x + cardW * 0.76f;

            // Left: Chest sprite on stone tile
            DrawTexFull(floorTex, {leftX - spr * 0.5f, flowY - spr * 0.5f, spr, spr});
            DrawTexFull(chestTex, {leftX - spr * 0.42f, flowY - spr * 0.42f, spr * 0.84f, spr * 0.84f});
            DrawRectangleLinesEx({leftX - spr * 0.5f, flowY - spr * 0.5f, spr, spr}, 1.5f * s, Color{230, 190, 100, 220});
            DrawTxtCentered(sansFont.font, "ALL CHESTS", leftX, flowY + spr * 0.58f, 14.0f * s, Color{235, 200, 120, 255});

            // Arrow connecting Chest -> Exit
            DrawArrow({leftX + spr * 0.62f, flowY}, {rightX - spr * 0.62f, flowY}, 3.0f * s, Color{220, 220, 230, 220});

            // Right: Exit toggling between SEALED and UNSEALED live!
            bool demoOpen = (std::fmod(animT, 3.4f) >= 1.7f);
            Rectangle exRec{rightX - spr * 0.5f, flowY - spr * 0.5f, spr, spr};
            if (demoOpen) {
                DrawTexFull(exitTex, exRec, Color{225, 255, 235, 255});
                DrawRectangleLinesEx(exRec, 2.0f * s, Color{110, 245, 200, 240});
                DrawTxtCentered(sansFont.font, "EXIT UNSEALED", rightX, flowY + spr * 0.58f, 14.0f * s, Color{120, 245, 205, 255});
            } else {
                DrawTexFull(exitTex, exRec, Color{120, 72, 78, 255});
                DrawLineEx({exRec.x + 8 * s, exRec.y + 8 * s}, {exRec.x + spr - 8 * s, exRec.y + spr - 8 * s}, 4.0f * s, Color{45, 20, 24, 240});
                DrawLineEx({exRec.x + spr - 8 * s, exRec.y + 8 * s}, {exRec.x + 8 * s, exRec.y + spr - 8 * s}, 4.0f * s, Color{45, 20, 24, 240});
                DrawRectangleLinesEx(exRec, 2.0f * s, Color{200, 70, 75, 220});
                DrawTxtCentered(sansFont.font, "EXIT SEALED", rightX, flowY + spr * 0.58f, 14.0f * s, Color{220, 95, 100, 255});
            }

            // Visual level chest curve icons (L1=0 .. L10=5)
            float row2Y = flowY + 115.0f * s;
            DrawTxtCentered(sansFont.font, "10 GROWING LEVELS  (AUTO-SAVED TO level.json)", c2.x + cardW * 0.5f, row2Y, 14.0f * s, Color{175, 175, 190, 255});
            float miniSz = 30.0f * s;
            float totW = 5 * miniSz + 4 * 8.0f * s;
            float mx = c2.x + (cardW - totW) * 0.5f;
            for (int i = 0; i < 5; ++i) {
                Rectangle ms{mx + i * (miniSz + 8.0f * s), row2Y + 28.0f * s, miniSz, miniSz};
                DrawRectangleRounded(ms, 0.2f, 4, Color{22, 22, 28, 255});
                DrawTexFull(chestTex, {ms.x + 3 * s, ms.y + 3 * s, ms.width - 6 * s, ms.height - 6 * s});
            }
            DrawTxtCentered(sansFont.font, "0 chests on Lvl 1  ->  up to 5 on Lvl 10", c2.x + cardW * 0.5f, c2.y + bodyH - 42.0f * s, 15.0f * s, Color{205, 205, 215, 255});

            // --- CARD 3: COUNTDOWN TIMER & PAUSE ---
            Rectangle c3{marginX + (cardW + cardGap) * 2.0f, bodyY, cardW, bodyH};
            DrawRectangleRounded(c3, 0.08f, 6, Color{10, 10, 14, 255});
            DrawRoundedBorder(c3, 0.08f, 6, std::max(1.0f, 1.3f * s), Color{55, 55, 65, 255});
            DrawTxtCentered(serifFont.font, "BEAT THE CLOCK", c3.x + cardW * 0.5f, c3.y + 18.0f * s, 23.0f * s, WHITE, 1.5f);

            // Ticking clock graphic + Jumpscare thumbnail
            float clockY = c3.y + 104.0f * s;
            float clockR = 34.0f * s;
            float clockCx = c3.x + cardW * 0.25f;
            float blink = 0.65f + 0.35f * std::sin(animT * 8.0f);
            Color urgCol{static_cast<unsigned char>(240 * blink), 65, 70, 255};
            DrawCircle(static_cast<int>(clockCx), static_cast<int>(clockY), clockR, Color{18, 14, 20, 255});
            DrawCircleLines(static_cast<int>(clockCx), static_cast<int>(clockY), clockR, urgCol);
            DrawLineEx({clockCx, clockY}, {clockCx, clockY - clockR * 0.58f}, 2.5f * s, WHITE);
            float hAng = -1.57f + animT * 1.4f;
            DrawLineEx({clockCx, clockY}, {clockCx + std::cos(hAng) * clockR * 0.7f, clockY + std::sin(hAng) * clockR * 0.7f}, 2.5f * s, urgCol);
            DrawTxtCentered(sansFont.font, "00:00", clockCx, clockY + clockR + 10.0f * s, 17.0f * s, urgCol);

            DrawArrow({clockCx + clockR + 12.0f * s, clockY}, {c3.x + cardW * 0.54f, clockY}, 3.0f * s, urgCol);

            Rectangle jsThumb{c3.x + cardW * 0.56f, clockY - 40.0f * s, cardW * 0.36f, 80.0f * s};
            DrawTexFull(jumpscareTex, jsThumb);
            DrawRectangleLinesEx(jsThumb, 1.6f * s, Color{175, 45, 50, 230});
            DrawTxtCentered(sansFont.font, "JUMPSCARE", jsThumb.x + jsThumb.width * 0.5f, jsThumb.y + jsThumb.height + 10.0f * s, 14.0f * s, Color{225, 110, 115, 255});

            // Utility keycaps (ESC Pause, M Mute, Ctrl+D Debug)
            float utilY = c3.y + 235.0f * s;
            DrawKeycap(sansFont.font, {c3.x + 26.0f * s, utilY, 64.0f * s, 32.0f * s}, "ESC", 14.0f * s, false, s);
            DrawTextEx(sansFont.font, "Pause / Exit Menu", {c3.x + 102.0f * s, utilY + 7.0f * s}, 16.0f * s, 0.8f, Color{215, 215, 225, 255});

            DrawKeycap(sansFont.font, {c3.x + 26.0f * s, utilY + 44.0f * s, 64.0f * s, 32.0f * s}, "M / L", 14.0f * s, false, s);
            DrawTextEx(sansFont.font, "Mute Audio / Toggle Lantern", {c3.x + 102.0f * s, utilY + 51.0f * s}, 16.0f * s, 0.8f, Color{215, 215, 225, 255});

            DrawTxtCentered(sansFont.font, "Escape the outer gate before time runs out", c3.x + cardW * 0.5f, c3.y + bodyH - 42.0f * s, 15.0f * s, Color{205, 205, 215, 255});
        }
        // =====================================================================
        // PAGE 2: STALKER VISION/HEARING & 5-SECOND SPACEBAR LURE
        // =====================================================================
        else if (page == 1) {
            float cardGap = 20.0f * s;
            float cardW = (contentW - cardGap) * 0.5f;

            // --- LEFT PANEL: STALKER VISION CONE & HEARING ---
            Rectangle c1{marginX, bodyY, cardW, bodyH};
            DrawRectangleRounded(c1, 0.06f, 6, Color{10, 10, 14, 255});
            DrawRoundedBorder(c1, 0.06f, 6, std::max(1.0f, 1.3f * s), Color{55, 55, 65, 255});
            DrawTxtCentered(serifFont.font, "THE STALKER: SIGHT & SOUND", c1.x + cardW * 0.5f, c1.y + 18.0f * s, 24.0f * s, WHITE, 1.5f);

            Rectangle arena1{c1.x + 26.0f * s, c1.y + 62.0f * s, cardW - 52.0f * s, bodyH - 170.0f * s};
            BeginScissorMode(static_cast<int>(arena1.x), static_cast<int>(arena1.y), static_cast<int>(arena1.width), static_cast<int>(arena1.height));
            float tile = 54.0f * s;
            int cols = static_cast<int>(std::ceil(arena1.width / tile));
            int rows = static_cast<int>(std::ceil(arena1.height / tile));
            for (int r = 0; r < rows; ++r) {
                for (int c = 0; c < cols; ++c) {
                    bool border = (r == 0 || r == rows - 1);
                    DrawTexFull(border ? wallTex : floorTex, {arena1.x + c * tile, arena1.y + r * tile, tile, tile});
                }
            }

            Vector2 mPos{arena1.x + arena1.width * 0.54f, arena1.y + arena1.height * 0.52f};
            // Forward 130-deg vision cone facing RIGHT
            float coneR = arena1.width * 0.42f;
            float halfRad = 65.0f * (3.14159265f / 180.0f);
            Vector2 prev{mPos.x + std::cos(-halfRad) * coneR, mPos.y + std::sin(-halfRad) * coneR};
            for (int i = 1; i <= 18; ++i) {
                float a = -halfRad + (2.0f * halfRad) * (i / 18.0f);
                Vector2 cur{mPos.x + std::cos(a) * coneR, mPos.y + std::sin(a) * coneR};
                DrawTriangle(mPos, cur, prev, Color{240, 185, 65, 45});
                DrawLineEx(prev, cur, 2.0f * s, Color{245, 195, 75, 190});
                prev = cur;
            }
            // Walk close-sense ring & Sprint hearing ring behind monster
            DrawCircleLines(static_cast<int>(mPos.x), static_cast<int>(mPos.y), tile * 1.15f, Color{255, 155, 75, 195});
            DrawCircleLines(static_cast<int>(mPos.x), static_cast<int>(mPos.y), tile * 1.95f, Color{235, 75, 75, 180});

            // Live animated Stalker facing RIGHT
            int mf = static_cast<int>(animT * 10.0f) % 8;
            float mSz = 68.0f * s;
            DrawSheetFrame(monsterTex, 8, 3, mf, 2, {mPos.x - mSz * 0.5f, mPos.y - mSz * 0.55f, mSz, mSz});

            // Safe sneaking Survivor behind the Stalker
            int pf = static_cast<int>(animT * 9.0f) % 8;
            float pSz = 56.0f * s;
            Vector2 pPos{arena1.x + arena1.width * 0.16f, mPos.y};
            DrawSheetFrame(playerWalkTex, 8, 3, pf, 2, {pPos.x - pSz * 0.5f, pPos.y - pSz * 0.55f, pSz, pSz}, true);
            DrawTxtCentered(sansFont.font, "SAFE (WALK)", pPos.x, pPos.y + pSz * 0.5f, 13.0f * s, Color{130, 235, 165, 255});
            DrawTxtCentered(sansFont.font, "VISION CONE", mPos.x + coneR * 0.55f, mPos.y - 10.0f * s, 14.0f * s, Color{250, 210, 105, 255});
            EndScissorMode();
            DrawRectangleLinesEx(arena1, 1.3f * s, Color{70, 70, 82, 255});

            // Color-coded legend under diorama
            float legY = arena1.y + arena1.height + 18.0f * s;
            DrawCircle(static_cast<int>(arena1.x + 10 * s), static_cast<int>(legY + 8 * s), 6 * s, Color{245, 195, 75, 255});
            DrawTextEx(sansFont.font, "130 deg Forward Sight  —  triggers CHASE", {arena1.x + 26 * s, legY}, 15.0f * s, 0.8f, Color{220, 220, 230, 255});
            DrawCircle(static_cast<int>(arena1.x + 10 * s), static_cast<int>(legY + 34 * s), 6 * s, Color{235, 85, 80, 255});
            DrawTextEx(sansFont.font, "Walk quietly behind it — Sprinting alerts it from further back!", {arena1.x + 26 * s, legY + 26 * s}, 15.0f * s, 0.8f, Color{220, 220, 230, 255});
            DrawTextEx(sansFont.font, "Listen for stereo footsteps & heartbeat when it gets close.", {arena1.x + 26 * s, legY + 52 * s}, 14.0f * s, 0.8f, Color{165, 165, 180, 255});

            // --- RIGHT PANEL: SPACEBAR 5-SECOND LURE ---
            Rectangle c2{marginX + cardW + cardGap, bodyY, cardW, bodyH};
            DrawRectangleRounded(c2, 0.06f, 6, Color{10, 10, 14, 255});
            DrawRoundedBorder(c2, 0.06f, 6, std::max(1.0f, 1.3f * s), Color{55, 55, 65, 255});
            DrawTxtCentered(serifFont.font, "SPACEBAR LURE (5.0s DECOY)", c2.x + cardW * 0.5f, c2.y + 18.0f * s, 24.0f * s, WHITE, 1.5f);

            Rectangle arena2{c2.x + 26.0f * s, c2.y + 62.0f * s, cardW - 52.0f * s, bodyH - 170.0f * s};
            BeginScissorMode(static_cast<int>(arena2.x), static_cast<int>(arena2.y), static_cast<int>(arena2.width), static_cast<int>(arena2.height));
            for (int r = 0; r < rows; ++r) {
                for (int c = 0; c < cols; ++c) {
                    bool border = (r == 0 || r == rows - 1);
                    DrawTexFull(border ? wallTex : floorTex, {arena2.x + c * tile, arena2.y + r * tile, tile, tile});
                }
            }

            // Ringing Lure Bell on the right with expanding cyan sound rings!
            Vector2 lurePos{arena2.x + arena2.width * 0.78f, arena2.y + arena2.height * 0.52f};
            for (int w = 0; w < 3; ++w) {
                float ph = std::fmod(animT * 1.25f + w * 0.333f, 1.0f);
                float rad = tile * (0.35f + ph * 2.1f);
                DrawCircleLines(static_cast<int>(lurePos.x), static_cast<int>(lurePos.y), rad,
                                Color{130, 230, 245, static_cast<unsigned char>((1.0f - ph) * 210.0f)});
            }
            float lSz = 48.0f * s;
            DrawTexFull(lureTex, {lurePos.x - lSz * 0.5f, lurePos.y - lSz * 0.5f, lSz, lSz});

            // Animated Stalker marching right PAST the Survivor straight to the Bell!
            float cyc = std::fmod(animT * 0.35f, 1.0f);
            float mx = arena2.x + arena2.width * (0.14f + 0.54f * cyc);
            Vector2 survPos{arena2.x + arena2.width * 0.42f, lurePos.y - 26.0f * s};
            DrawSheetFrame(playerRunTex, 8, 3, static_cast<int>(animT * 16.0f) % 8, 2,
                           {survPos.x - pSz * 0.5f, survPos.y - pSz * 0.5f, pSz, pSz}, true);
            DrawSheetFrame(monsterTex, 8, 3, static_cast<int>(animT * 13.0f) % 8, 2,
                           {mx - mSz * 0.5f, lurePos.y - mSz * 0.45f, mSz, mSz});
            DrawTxtCentered(sansFont.font, "SKIPS YOU -> GOES TO LURE", arena2.x + arena2.width * 0.48f, arena2.y + 14.0f * s, 14.0f * s, Color{140, 240, 255, 255});
            EndScissorMode();
            DrawRectangleLinesEx(arena2, 1.3f * s, Color{70, 70, 82, 255});

            float lLegY = arena2.y + arena2.height + 20.0f * s;
            DrawKeycap(sansFont.font, {arena2.x, lLegY + 4.0f * s, 108.0f * s, 38.0f * s}, "SPACE", 16.0f * s, true, s);
            DrawTextEx(sansFont.font, "Drops bell on your tile for 5.0 seconds.", {arena2.x + 122.0f * s, lLegY + 2.0f * s}, 16.0f * s, 0.8f, WHITE);
            DrawTextEx(sansFont.font, "Overrides CHASE & holds the Stalker away so you can escape!", {arena2.x + 122.0f * s, lLegY + 28.0f * s}, 14.5f * s, 0.8f, Color{175, 195, 205, 255});
        }
        // =====================================================================
        // PAGE 3: RHYTHM RITUAL & NIGHT WATCH PENALTY
        // =====================================================================
        else {
            float cardGap = 20.0f * s;
            float cardW = (contentW - cardGap) * 0.5f;

            // --- LEFT PANEL: RHYTHM RITUAL ---
            Rectangle c1{marginX, bodyY, cardW, bodyH};
            DrawRectangleRounded(c1, 0.06f, 6, Color{10, 10, 14, 255});
            DrawRoundedBorder(c1, 0.06f, 6, std::max(1.0f, 1.3f * s), Color{55, 55, 65, 255});
            DrawTxtCentered(serifFont.font, "RHYTHM RITUAL (CHESTS)", c1.x + cardW * 0.5f, c1.y + 18.0f * s, 24.0f * s, WHITE, 1.5f);

            // Animated mini 4-lane rhythm highway
            Rectangle hwy{c1.x + 56.0f * s, c1.y + 62.0f * s, cardW - 112.0f * s, bodyH - 185.0f * s};
            DrawRectangleRec(hwy, Color{6, 6, 9, 255});
            float lw = hwy.width / 4.0f;
            float hitLineY = hwy.y + hwy.height * 0.78f;
            const std::array<Color, 4> laneCols = {
                Color{140, 34, 46, 75}, Color{95, 48, 125, 75},
                Color{34, 105, 88, 75}, Color{160, 98, 38, 75}
            };
            const std::array<const char*, 4> laneLbls = {"D / 1", "F / 2", "J / 3", "K / 4"};

            BeginScissorMode(static_cast<int>(hwy.x), static_cast<int>(hwy.y), static_cast<int>(hwy.width), static_cast<int>(hwy.height));
            for (int l = 0; l < 4; ++l) {
                float lx = hwy.x + l * lw;
                DrawRectangleRec({lx, hwy.y, lw, hwy.height}, laneCols[l]);
                DrawLineEx({lx, hwy.y}, {lx, hwy.y + hwy.height}, 1.0f, Color{45, 45, 55, 200});

                // Falling skull sprite per lane
                float fall = std::fmod(animT * 0.55f + l * 0.27f, 1.0f);
                float ny = hwy.y + fall * hwy.height;
                float nSz = lw * 0.44f;
                DrawTexFull(bonesTex, {lx + (lw - nSz) * 0.5f, ny - nSz * 0.5f, nSz, nSz * 0.75f});
            }
            DrawLineEx({hwy.x, hitLineY}, {hwy.x + hwy.width, hitLineY}, 3.0f * s, Color{245, 225, 175, 240});
            EndScissorMode();
            DrawRectangleLinesEx(hwy, 1.3f * s, Color{75, 75, 88, 255});

            // 4 lane keycaps right beneath the highway
            float capY = hwy.y + hwy.height + 12.0f * s;
            for (int l = 0; l < 4; ++l) {
                float fall = std::fmod(animT * 0.55f + l * 0.27f, 1.0f);
                bool lit = std::fabs(fall - 0.78f) < 0.08f;
                DrawKeycap(sansFont.font, {hwy.x + l * lw + 6.0f * s, capY, lw - 12.0f * s, 32.0f * s}, laneLbls[l], 14.0f * s, lit, s);
            }
            DrawTxtCentered(sansFont.font, "Strike skulls on the line  —  Hit 60% to unlock the chest!", c1.x + cardW * 0.5f, capY + 46.0f * s, 15.0f * s, Color{215, 215, 225, 255});
            DrawTxtCentered(sansFont.font, "Failing triggers Night Watch Penalty & alerts the Stalker.", c1.x + cardW * 0.5f, capY + 70.0f * s, 14.0f * s, Color{175, 150, 155, 255});

            // --- RIGHT PANEL: NIGHT WATCH PENALTY ---
            Rectangle c2{marginX + cardW + cardGap, bodyY, cardW, bodyH};
            DrawRectangleRounded(c2, 0.06f, 6, Color{10, 10, 14, 255});
            DrawRoundedBorder(c2, 0.06f, 6, std::max(1.0f, 1.3f * s), Color{55, 55, 65, 255});
            DrawTxtCentered(serifFont.font, "NIGHT WATCH PENALTY", c2.x + cardW * 0.5f, c2.y + 18.0f * s, 24.0f * s, WHITE, 1.5f);

            Rectangle roomBox{c2.x + 26.0f * s, c2.y + 62.0f * s, cardW - 52.0f * s, bodyH - 185.0f * s};
            DrawTexFull(bedroomTex, roomBox, Color{145, 145, 155, 255});
            // Peeking hollow face + sweeping flashlight spotlight
            float flashPulse = 0.5f + 0.5f * std::sin(animT * 3.0f);
            float fSz = roomBox.height * 0.48f;
            DrawTexFull(hollowFaceTex, {roomBox.x + roomBox.width * 0.5f - fSz * 0.5f, roomBox.y + roomBox.height * 0.24f, fSz, fSz},
                        Color{235, 235, 245, static_cast<unsigned char>(135 + 115 * flashPulse)});
            Vector2 beamPt{
                roomBox.x + roomBox.width * (0.5f + 0.16f * std::sin(animT * 2.1f)),
                roomBox.y + roomBox.height * 0.48f
            };
            DrawCircleLines(static_cast<int>(beamPt.x), static_cast<int>(beamPt.y), 46.0f * s, Color{255, 245, 200, 185});
            DrawRectangleLinesEx(roomBox, 1.3f * s, Color{75, 75, 88, 255});

            float pCapY = roomBox.y + roomBox.height + 14.0f * s;
            DrawKeycap(sansFont.font, {roomBox.x, pCapY, 106.0f * s, 32.0f * s}, "W A S D", 14.0f * s, false, s);
            DrawTextEx(sansFont.font, "Check Left Hall, Closet, Right Hall & Bed", {roomBox.x + 118.0f * s, pCapY + 7.0f * s}, 15.0f * s, 0.8f, Color{215, 215, 225, 255});

            DrawKeycap(sansFont.font, {roomBox.x, pCapY + 42.0f * s, 106.0f * s, 32.0f * s}, "L-CLICK", 14.0f * s, flashPulse > 0.7f, s);
            DrawTextEx(sansFont.font, "Burst-Flash intruders away — survive 12AM to 6AM!", {roomBox.x + 118.0f * s, pCapY + 49.0f * s}, 15.0f * s, 0.8f, Color{215, 215, 225, 255});
        }

        // Bottom Navigation Buttons
        auto drawNavBtn = [&](Rectangle rec, const char* txt, bool primary) {
            bool hov = CheckCollisionPointRec(mousePos, rec);
            DrawRectangleRounded(rec, 0.2f, 6, hov ? Color{235, 235, 240, 255} : (primary ? Color{26, 26, 32, 255} : Color{12, 12, 16, 255}));
            DrawRoundedBorder(rec, 0.2f, 6, std::max(1.2f, 1.4f * s), hov ? WHITE : (primary ? Color{180, 180, 195, 255} : Color{75, 75, 88, 255}));
            DrawTxtCentered(sansFont.font, txt, rec.x + rec.width * 0.5f, rec.y + (rec.height - 17.0f * s) * 0.5f, 17.0f * s, hov ? BLACK : WHITE);
        };
        drawNavBtn(prevBtn, "<  PREV", false);
        drawNavBtn(backBtn, startGameMode ? "BEGIN  [ENTER]" : "BACK  [ESC]", true);
        drawNavBtn(nextBtn, "NEXT  >", false);

        EndDrawing();
    }

    if (floorTex.id > 0) UnloadTexture(floorTex);
    if (wallTex.id > 0) UnloadTexture(wallTex);
    if (chestTex.id > 0) UnloadTexture(chestTex);
    if (exitTex.id > 0) UnloadTexture(exitTex);
    if (torchTex.id > 0) UnloadTexture(torchTex);
    if (bonesTex.id > 0) UnloadTexture(bonesTex);
    if (playerWalkTex.id > 0) UnloadTexture(playerWalkTex);
    if (playerRunTex.id > 0) UnloadTexture(playerRunTex);
    if (lureTex.id > 0) UnloadTexture(lureTex);
    if (monsterTex.id > 0) UnloadTexture(monsterTex);
    if (jumpscareTex.id > 0) UnloadTexture(jumpscareTex);
    if (bedroomTex.id > 0) UnloadTexture(bedroomTex);
    if (hollowFaceTex.id > 0) UnloadTexture(hollowFaceTex);
    serifFont.unload();
    sansFont.unload();

    return !WindowShouldClose();
}
