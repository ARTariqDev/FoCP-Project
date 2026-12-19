#include "hud.hpp"

#include <cmath>
#include <string>
#include <vector>

using namespace std;

// HUD colors
const Color PANEL_DARK_BG = {10, 8, 16, 208};
const Color BELT_BG = {10, 8, 16, 222};
const Color HINT_BG = {10, 8, 16, 170};
const Color DIVIDER_COL = {75, 50, 62, 190};

const Color LEVEL_TEXT_COL = {240, 125, 120, 255};
const Color TIMER_TEXT_COL = {235, 215, 185, 255};
const Color TIMER_BAR_BG = {28, 22, 36, 240};
const Color TIMER_BAR_NORMAL = {210, 165, 95, 255};
const Color TIMER_BAR_URGENT = {235, 65, 70, 255};

const Color CHEST_DONE_BG = {52, 40, 22, 230};
const Color CHEST_DONE_BORDER = {245, 200, 95, 240};
const Color CHEST_TODO_BG = {22, 18, 30, 210};
const Color CHEST_TODO_BORDER = {72, 58, 76, 175};
const Color CHEST_TODO_TINT = {115, 100, 110, 105};

const Color LOCK_OPEN = {110, 245, 200, 255};
const Color LOCK_OPEN_FILL = {35, 145, 120, 255};
const Color LOCK_CLOSED = {225, 85, 90, 255};
const Color LOCK_CLOSED_FILL = {130, 32, 40, 255};

const Color PAUSE_DIM_BG = {0, 0, 0, 218};
const Color PAUSE_ITEM_IDLE = {145, 145, 155, 255};
const Color PAUSE_DOT = {165, 18, 24, 255};

// =============================================================================
// Small icon helpers
// =============================================================================

static void drawPadlockIcon(float centerX, float centerY, bool unlocked, float scale, float lineThick) {
    float bodyW = 18.0f * scale;
    float bodyH = 14.0f * scale;
    float shackleR = 6.5f * scale;
    Rectangle body = {centerX - bodyW * 0.5f, centerY - bodyH * 0.45f, bodyW, bodyH};

    if (unlocked) {
        DrawCircleLines((int)(centerX + 5.0f * scale), (int)(centerY - bodyH * 0.65f),
                        shackleR, LOCK_OPEN);
        DrawRectangleRounded(body, 0.25f, 4, LOCK_OPEN_FILL);
        drawRoundedLinesCompat(body, 0.25f, 4, lineThick, LOCK_OPEN);
        DrawCircle((int)centerX, (int)(centerY + 1.0f * scale), 2.5f * scale, {15, 35, 32, 255});
    } else {
        DrawCircleLines((int)centerX, (int)(centerY - bodyH * 0.45f),
                        shackleR, LOCK_CLOSED);
        DrawRectangleRounded(body, 0.25f, 4, LOCK_CLOSED_FILL);
        drawRoundedLinesCompat(body, 0.25f, 4, lineThick, LOCK_CLOSED);
        DrawCircle((int)centerX, (int)(centerY + 1.0f * scale), 2.5f * scale, {25, 10, 14, 255});
    }
}

static void drawLightningIcon(float centerX, float centerY, float scale, Color color) {
    DrawTriangle({centerX + 3.0f * scale, centerY - 11.0f * scale},
                 {centerX - 6.0f * scale, centerY + 1.0f * scale},
                 {centerX + 1.0f * scale, centerY + 1.0f * scale},
                 color);
    DrawTriangle({centerX - 1.0f * scale, centerY - 1.0f * scale},
                 {centerX - 3.0f * scale, centerY + 11.0f * scale},
                 {centerX + 6.0f * scale, centerY - 1.0f * scale},
                 color);
}

// =============================================================================
// Top-left: Level, chest progress, and exit lock
// =============================================================================

static void drawLevelAndKeysPanel(const MazeGameState& state, const MazeTextures& textures,
                                  float hudScale, float pad, float innerPad) {
    bool exitUnlocked = state.isExitUnlocked();
    int lvlFont = (int)roundf(20.0f * hudScale);
    const char* lvlStr = TextFormat("LVL %d/%d", state.currentLevel, MAX_LEVELS);
    int lvlWidth = MeasureText(lvlStr, lvlFont);

    float iconSize = 30.0f * hudScale;
    float iconGap = 6.0f * hudScale;
    int totalChests = state.maze.getTotalChests();
    float chestsWidth = (totalChests > 0)
        ? (totalChests * iconSize + (totalChests - 1) * iconGap)
        : 0.0f;
    float dividerGap = 14.0f * hudScale;
    float lockAreaW = 36.0f * hudScale;

    float boxW = innerPad * 2 + lvlWidth + dividerGap
               + (totalChests > 0 ? chestsWidth + dividerGap : 0.0f) + lockAreaW;
    float boxH = ((float)lvlFont > iconSize ? (float)lvlFont : iconSize) + innerPad * 2;
    Rectangle box = {pad, pad, boxW, boxH};

    float borderThick = minScaled(1.4f, hudScale, 1.2f);
    float sepThick = minScaled(1.0f, hudScale, 1.0f);
    Color borderCol = exitUnlocked ? HUD_EXIT_OPEN_BORDER : HUD_PANEL_BORDER;

    DrawRectangleRounded(box, 0.22f, 6, HUD_PANEL_BG);
    drawRoundedLinesCompat(box, 0.22f, 6, borderThick, borderCol);

    float curX = box.x + innerPad;
    float midY = box.y + box.height * 0.5f;

    DrawText(lvlStr, (int)curX, (int)(midY - lvlFont * 0.5f), lvlFont, LEVEL_TEXT_COL);
    curX += lvlWidth + dividerGap * 0.5f;
    DrawLineEx({curX, box.y + 8 * hudScale}, {curX, box.y + boxH - 8 * hudScale},
               sepThick, DIVIDER_COL);
    curX += dividerGap * 0.5f;

    if (totalChests > 0) {
        Rectangle src = {0, 0, (float)textures.chest.width, (float)textures.chest.height};
        float iconPad = 3.0f * hudScale;

        for (int i = 0; i < totalChests; i++) {
            bool collected = (i < state.keysCollected);
            Rectangle slot = {curX, midY - iconSize * 0.5f, iconSize, iconSize};
            Color slotBg = collected ? CHEST_DONE_BG : CHEST_TODO_BG;
            Color slotBorder = collected ? CHEST_DONE_BORDER : CHEST_TODO_BORDER;
            Color tint = collected ? WHITE : CHEST_TODO_TINT;

            DrawRectangleRounded(slot, 0.2f, 4, slotBg);
            drawRoundedLinesCompat(slot, 0.2f, 4, sepThick, slotBorder);

            Rectangle dst = {
                slot.x + iconPad,
                slot.y + iconPad,
                slot.width - iconPad * 2,
                slot.height - iconPad * 2
            };
            DrawTexturePro(textures.chest, src, dst, {0, 0}, 0.0f, tint);
            curX += iconSize + iconGap;
        }

        curX += (dividerGap - iconGap) * 0.5f;
        DrawLineEx({curX, box.y + 8 * hudScale}, {curX, box.y + boxH - 8 * hudScale},
                   sepThick, DIVIDER_COL);
        curX += dividerGap * 0.5f;
    }

    drawPadlockIcon(curX + lockAreaW * 0.5f, midY + 3.0f * hudScale,
                    exitUnlocked, hudScale, sepThick);
}

// =============================================================================
// Top-right: Countdown timer & pause button
// =============================================================================

static void drawPauseButton(MazeGameState& state, MazeAudio& audio, Rectangle pauseBtn,
                            float hudScale, float borderThick, Vector2 mousePos) {
    bool hovered = !state.paused && CheckCollisionPointRec(mousePos, pauseBtn);
    Color bg = hovered ? Color{36, 36, 46, 235} : PANEL_DARK_BG;
    Color border = hovered ? WHITE : Color{95, 95, 110, 210};
    Color iconCol = hovered ? WHITE : Color{225, 225, 235, 240};

    DrawRectangleRounded(pauseBtn, 0.22f, 6, bg);
    drawRoundedLinesCompat(pauseBtn, 0.22f, 6, borderThick, border);

    float barW = 5.0f * hudScale;
    float iconH = 20.0f * hudScale;
    float centerX = pauseBtn.x + pauseBtn.width * 0.5f;
    float centerY = pauseBtn.y + pauseBtn.height * 0.5f;
    DrawRectangleRounded({centerX - barW * 1.5f, centerY - iconH * 0.5f, barW, iconH},
                         0.3f, 3, iconCol);
    DrawRectangleRounded({centerX + barW * 0.5f, centerY - iconH * 0.5f, barW, iconH},
                         0.3f, 3, iconCol);

    if (hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && state.phase == GamePhase::PLAYING) {
        setMazePaused(state, audio, true);
    }
}

static void drawTimerAndPausePanel(MazeGameState& state, MazeAudio& audio, int viewW,
                                   float hudScale, float pad, float innerPad,
                                   Vector2 mousePos, float timeSec) {
    int totalSec = (int)ceilf(state.timeRemaining);
    if (totalSec < 0) totalSec = 0;

    const char* timerStr = TextFormat("%02d:%02d", totalSec / 60, totalSec % 60);
    int timerFont = (int)roundf(26.0f * hudScale);
    int textWidth = MeasureText(timerStr, timerFont);

    float clockR = 12.0f * hudScale;
    float clockGap = 10.0f * hudScale;
    float barH = 5.0f * hudScale;
    float boxW = innerPad * 2 + clockR * 2 + clockGap + textWidth;
    float boxH = innerPad * 2 + timerFont + 6.0f * hudScale + barH;
    float borderThick = minScaled(1.4f, hudScale, 1.2f);

    float pauseGap = 10.0f * hudScale;
    Rectangle pauseBtn = {(float)viewW - boxH - pad, pad, boxH, boxH};
    drawPauseButton(state, audio, pauseBtn, hudScale, borderThick, mousePos);

    Rectangle box = {pauseBtn.x - boxW - pauseGap, pad, boxW, boxH};
    bool lowTime = (state.timeRemaining <= LOW_TIME_WARNING_SEC);
    float pulse = lowTime ? (0.65f + 0.35f * sinf(timeSec * 10.0f)) : 1.0f;
    Color accent = lowTime
        ? Color{(unsigned char)(255 * pulse), 75, 80, 255}
        : TIMER_TEXT_COL;
    Color borderCol = lowTime ? Color{235, 65, 70, 240} : Color{110, 46, 52, 225};

    DrawRectangleRounded(box, 0.22f, 6, PANEL_DARK_BG);
    drawRoundedLinesCompat(box, 0.22f, 6, borderThick, borderCol);

    float limit = state.levelCfg.timeLimitSec > 1.0f ? state.levelCfg.timeLimitSec : 1.0f;
    float timeFrac = clampf(state.timeRemaining / limit, 0.0f, 1.0f);
    float clockX = box.x + innerPad + clockR;
    float clockY = box.y + innerPad + timerFont * 0.5f;
    float handThick = minScaled(1.6f, hudScale, 1.5f);

    DrawCircle((int)clockX, (int)clockY, clockR, {22, 18, 30, 240});
    DrawCircleLines((int)clockX, (int)clockY, clockR, accent);

    float handAngle = -1.5708f + (1.0f - timeFrac) * 6.28318f;
    Color handCol = lowTime ? Color{255, 80, 80, 255} : Color{235, 180, 95, 255};
    DrawLineEx({clockX, clockY}, {clockX, clockY - clockR * 0.58f}, handThick, accent);
    DrawLineEx({clockX, clockY},
               {clockX + cosf(handAngle) * clockR * 0.72f,
                clockY + sinf(handAngle) * clockR * 0.72f},
               handThick, handCol);

    DrawText(timerStr,
             (int)(box.x + innerPad + clockR * 2 + clockGap),
             (int)(box.y + innerPad),
             timerFont, accent);

    Rectangle barBg = {
        box.x + innerPad,
        box.y + innerPad + timerFont + 5.0f * hudScale,
        boxW - innerPad * 2,
        barH
    };
    DrawRectangleRounded(barBg, 0.5f, 4, TIMER_BAR_BG);
    if (timeFrac > 0.001f) {
        Color fillCol = lowTime ? TIMER_BAR_URGENT : TIMER_BAR_NORMAL;
        DrawRectangleRounded({barBg.x, barBg.y, barBg.width * timeFrac, barBg.height},
                             0.5f, 4, fillCol);
    }
}

// =============================================================================
// Bottom-left: Stamina bar
// =============================================================================

static void drawStaminaPanel(const Player& player, int viewH,
                             float hudScale, float pad, float timeSec) {
    float frac = clampf(player.stamina / MAX_STAMINA, 0.0f, 1.0f);
    bool isLow = player.exhausted || frac < 0.28f;
    float warnPulse = 0.70f + 0.30f * sinf(timeSec * 9.0f);

    float boxW = 240.0f * hudScale;
    float boxH = 44.0f * hudScale;
    Rectangle box = {pad, (float)viewH - boxH - pad, boxW, boxH};
    float borderThick = minScaled(1.4f, hudScale, 1.2f);
    Color borderCol = isLow ? Color{220, 65, 70, 235} : Color{95, 75, 85, 215};

    DrawRectangleRounded(box, 0.25f, 6, HUD_PANEL_BG);
    drawRoundedLinesCompat(box, 0.25f, 6, borderThick, borderCol);

    float midY = box.y + boxH * 0.5f;
    Color boltCol = isLow
        ? Color{(unsigned char)(240 * warnPulse), 70, 75, 255}
        : (player.sprinting ? Color{255, 225, 120, 255} : Color{220, 175, 95, 255});
    drawLightningIcon(box.x + 20.0f * hudScale, midY, hudScale, boltCol);

    Rectangle barBg = {
        box.x + 38.0f * hudScale,
        midY - 7.0f * hudScale,
        boxW - 50.0f * hudScale,
        14.0f * hudScale
    };
    DrawRectangleRounded(barBg, 0.4f, 4, {26, 22, 36, 245});

    if (frac > 0.001f) {
        Color fillCol = isLow
            ? Color{220, 65, 70, 255}
            : (player.sprinting ? Color{250, 205, 110, 255} : Color{205, 160, 88, 255});
        DrawRectangleRounded({barBg.x, barBg.y, barBg.width * frac, barBg.height},
                             0.4f, 4, fillCol);
    }

    if (player.exhausted) {
        float thresholdX = barBg.x + barBg.width * (EXHAUSTION_RECOVERY / MAX_STAMINA);
        float markerThick = minScaled(1.8f, hudScale, 1.5f);
        DrawLineEx({thresholdX, barBg.y - 2.0f * hudScale},
                   {thresholdX, barBg.y + barBg.height + 2.0f * hudScale},
                   markerThick, {255, 230, 230, 225});
    }

    drawRoundedLinesCompat(barBg, 0.4f, 4, minScaled(1.0f, hudScale, 1.0f), {105, 86, 96, 215});
}

// =============================================================================
// Bottom-center: Lure belt
// =============================================================================

static void drawLureBelt(const MazeGameState& state, const MazeTextures& textures,
                         int viewW, int viewH, float hudScale, float pad, float timeSec) {
    int totalLures = state.levelCfg.lureCount;
    float slotSize = 48.0f * hudScale;
    float slotGap = 8.0f * hudScale;
    float slotsWidth = totalLures * slotSize + (totalLures > 0 ? totalLures - 1 : 0) * slotGap;

    int keyFont = (int)roundf(13.0f * hudScale);
    int countFont = (int)roundf(24.0f * hudScale);
    const char* spaceLbl = "SPACE";
    const char* countLbl = TextFormat("x%d", state.luresRemaining);
    float keyCapW = MeasureText(spaceLbl, keyFont) + 16.0f * hudScale;
    float keyCapH = 24.0f * hudScale;
    float countW = MeasureText(countLbl, countFont) + 8.0f * hudScale;

    bool lureActive = state.activeLure.active;
    float activeBarH = lureActive ? (7.0f * hudScale) : 0.0f;
    float activeGap = lureActive ? (7.0f * hudScale) : 0.0f;
    float padX = 14.0f * hudScale;
    float padY = 10.0f * hudScale;

    float beltW = padX * 2 + keyCapW + 12.0f * hudScale + slotsWidth + 12.0f * hudScale + countW;
    float beltH = padY * 2 + slotSize + activeGap + activeBarH;
    Rectangle belt = {(viewW - beltW) * 0.5f, viewH - beltH - pad, beltW, beltH};

    Color borderCol = lureActive
        ? Color{120, 230, 245, 245}
        : (state.luresRemaining == 0 ? Color{140, 48, 52, 220} : Color{165, 130, 75, 230});
    DrawRectangleRounded(belt, 0.22f, 6, BELT_BG);
    drawRoundedLinesCompat(belt, 0.22f, 6, minScaled(1.8f, hudScale, 1.5f), borderCol);

    float slotRowY = belt.y + padY;
    float slotMidY = slotRowY + slotSize * 0.5f;

    // SPACE keycap badge
    Rectangle keyCap = {belt.x + padX, slotMidY - keyCapH * 0.5f, keyCapW, keyCapH};
    Color keyBg = lureActive ? Color{28, 72, 85, 245} : Color{32, 26, 44, 245};
    Color keyBorder = lureActive ? Color{135, 235, 250, 245} : Color{145, 125, 155, 220};
    Color keyTextCol = lureActive ? Color{170, 248, 255, 255} : Color{230, 220, 200, 255};
    DrawRectangleRounded(keyCap, 0.28f, 4, keyBg);
    drawRoundedLinesCompat(keyCap, 0.28f, 4, minScaled(1.0f, hudScale, 1.0f), keyBorder);

    int spaceWidth = MeasureText(spaceLbl, keyFont);
    DrawText(spaceLbl,
             (int)(keyCap.x + (keyCap.width - spaceWidth) * 0.5f),
             (int)(keyCap.y + (keyCap.height - keyFont) * 0.5f),
             keyFont, keyTextCol);

    // Individual lure bell slots
    float curX = keyCap.x + keyCap.width + 12.0f * hudScale;
    Rectangle lureSrc = {0, 0, (float)textures.lure.width, (float)textures.lure.height};
    float slotThick = minScaled(1.3f, hudScale, 1.2f);
    float iconPad = 5.0f * hudScale;

    for (int i = 0; i < totalLures; i++) {
        bool available = (i < state.luresRemaining);
        bool ringing = lureActive && (i == state.luresRemaining);
        Rectangle slot = {curX, slotRowY, slotSize, slotSize};

        Color bg = ringing
            ? Color{24, 65, 76, 240}
            : (available ? Color{36, 28, 20, 235} : Color{18, 15, 24, 195});
        Color bdr = ringing
            ? Color{130, 240, 255, 255}
            : (available ? Color{225, 178, 92, 235} : Color{60, 52, 68, 150});
        Color tint = ringing
            ? Color{185, 250, 255, 255}
            : (available ? WHITE : Color{90, 82, 98, 55});

        DrawRectangleRounded(slot, 0.22f, 4, bg);
        drawRoundedLinesCompat(slot, 0.22f, 4, slotThick, bdr);

        float wobble = ringing ? (sinf(timeSec * 28.0f) * 9.0f) : 0.0f;
        Rectangle dst = {
            slot.x + slot.width * 0.5f,
            slot.y + slot.height * 0.5f,
            slot.width - iconPad * 2,
            slot.height - iconPad * 2
        };
        DrawTexturePro(textures.lure, lureSrc, dst,
                       {dst.width * 0.5f, dst.height * 0.5f}, wobble, tint);
        curX += slotSize + slotGap;
    }

    float countX = curX - slotGap + 12.0f * hudScale;
    Color countCol = (state.luresRemaining == 0)
        ? Color{215, 75, 80, 255}
        : (lureActive ? Color{140, 240, 255, 255} : Color{245, 205, 120, 255});
    DrawText(countLbl, (int)countX, (int)(slotMidY - countFont * 0.5f), countFont, countCol);

    if (lureActive) {
        float frac = clampf(state.activeLure.timer / state.activeLure.duration, 0.0f, 1.0f);
        Rectangle barBg = {belt.x + padX, slotRowY + slotSize + activeGap, beltW - padX * 2, activeBarH};
        DrawRectangleRounded(barBg, 0.5f, 4, {18, 34, 42, 240});
        DrawRectangleRounded({barBg.x, barBg.y, barBg.width * frac, barBg.height},
                             0.5f, 4, {125, 235, 250, 255});
    }
}

// =============================================================================
// Bottom-right: Controls hint
// =============================================================================

static void drawControlsHint(const MazeAudio& audio, int viewW, int viewH,
                             float hudScale, float pad, float innerPad) {
    int fontSize = (int)roundf(13.0f * hudScale);
    const char* hint = audio.muted
        ? "Shift: Run  |  ESC: Pause  |  M: Unmute  |  Ctrl+D: Debug"
        : "Shift: Run  |  ESC: Pause  |  M: Mute  |  Ctrl+D: Debug";
    float boxW = MeasureText(hint, fontSize) + innerPad * 2;
    float boxH = fontSize + 16.0f * hudScale;
    Rectangle box = {viewW - boxW - pad, viewH - boxH - pad, boxW, boxH};

    DrawRectangleRounded(box, 0.25f, 6, HINT_BG);
    drawRoundedLinesCompat(box, 0.25f, 6, minScaled(0.9f, hudScale, 1.0f), {75, 58, 72, 160});
    DrawText(hint, (int)(box.x + innerPad), (int)(box.y + (boxH - fontSize) * 0.5f),
             fontSize, {175, 170, 190, 220});
}

// =============================================================================
// Public HUD, status banner, and pause menu
// =============================================================================

void drawMazeHud(MazeGameState& state, MazeAudio& audio, const MazeTextures& textures,
                 int viewW, int viewH, float uiScale, Vector2 mousePos, float timeSec) {
    float scaleW = (float)viewW / HUD_REF_WIDTH;
    if (scaleW < HUD_MIN_SCALE_W) scaleW = HUD_MIN_SCALE_W;
    float hudScale = (uiScale < scaleW) ? uiScale : scaleW;
    float pad = 18.0f * hudScale;
    float innerPad = 12.0f * hudScale;

    drawLevelAndKeysPanel(state, textures, hudScale, pad, innerPad);
    drawTimerAndPausePanel(state, audio, viewW, hudScale, pad, innerPad, mousePos, timeSec);
    drawStaminaPanel(state.player, viewH, hudScale, pad, timeSec);
    drawLureBelt(state, textures, viewW, viewH, hudScale, pad, timeSec);
    drawControlsHint(audio, viewW, viewH, hudScale, pad, innerPad);
}

void drawStatusBanner(const MazeGameState& state, int viewW, int viewH,
                      float uiScale, float debugPanelX) {
    if (state.bannerTimer <= 0.0f || state.bannerText.empty() || state.phase != GamePhase::PLAYING) {
        return;
    }

    float fade = state.bannerTimer / 0.7f;
    if (fade > 1.0f) fade = 1.0f;

    int fontSize = (int)roundf(16.0f * uiScale);
    int padX = (int)roundf(20.0f * uiScale);
    int padY = (int)roundf(10.0f * uiScale);
    int bannerW = MeasureText(state.bannerText.c_str(), fontSize) + padX * 2;
    int bannerH = fontSize + padY * 2;

    int centerX = state.debugMode ? (int)(debugPanelX * 0.5f) : (viewW / 2);
    int bannerX = centerX - bannerW / 2;
    if (bannerX < 12) bannerX = 12;
    int bannerY = state.debugMode
        ? (viewH - bannerH - (int)roundf(22.0f * uiScale))
        : (int)roundf(82.0f * uiScale);

    Color bg = {10, 8, 16, (unsigned char)(215 * fade)};
    Color border = {
        state.bannerColor.r,
        state.bannerColor.g,
        state.bannerColor.b,
        (unsigned char)(210 * fade)
    };
    Color fg = {
        state.bannerColor.r,
        state.bannerColor.g,
        state.bannerColor.b,
        (unsigned char)(255 * fade)
    };

    Rectangle rec = {(float)bannerX, (float)bannerY, (float)bannerW, (float)bannerH};
    DrawRectangleRounded(rec, 0.25f, 6, bg);
    drawRoundedLinesCompat(rec, 0.25f, 6, minScaled(1.0f, uiScale, 1.0f), border);
    DrawText(state.bannerText.c_str(), bannerX + padX, bannerY + padY, fontSize, fg);
}

void drawPauseMenu(MazeGameState& state, MazeAudio& audio, const MazeCallbacks& callbacks,
                   const CleanFont& serif, const CleanFont& sans,
                   int viewW, int viewH, float uiScale, Vector2 mousePos,
                   void (*onRestartLevel)(MazeGameState&, MazeAudio&)) {
    if (!state.paused || state.phase != GamePhase::PLAYING) return;

    DrawRectangle(0, 0, viewW, viewH, PAUSE_DIM_BG);

    vector<const char*> items;
    items.push_back("RESUME");
    if (callbacks.onOpenTutorial) items.push_back("TUTORIAL");
    items.push_back("RESTART LEVEL");
    items.push_back("MAIN MENU");
    items.push_back("EXIT GAME");
    int count = (int)items.size();

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        state.pauseSelected = (state.pauseSelected + count - 1) % count;
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        state.pauseSelected = (state.pauseSelected + 1) % count;
    }

    float titleSize = 58.0f * uiScale;
    Vector2 titleMeasured = MeasureTextEx(serif.font, "PAUSED", titleSize, 3.0f);
    float titleY = viewH * 0.20f;
    DrawTextEx(serif.font, "PAUSED",
               {(viewW - titleMeasured.x) * 0.5f, titleY}, titleSize, 3.0f, WHITE);

    float lineW = 140.0f * uiScale;
    float lineY = titleY + titleMeasured.y + 12.0f * uiScale;
    DrawLineEx({(viewW - lineW) * 0.5f, lineY}, {(viewW + lineW) * 0.5f, lineY},
               1.5f * uiScale, {110, 110, 120, 180});

    float itemFont = 26.0f * uiScale;
    float itemH = 54.0f * uiScale;
    float itemW = 320.0f * uiScale;
    float startY = titleY + titleMeasured.y + 48.0f * uiScale;

    int picked = -1;
    for (int i = 0; i < count; i++) {
        Rectangle rec = {(viewW - itemW) * 0.5f, startY + i * itemH, itemW, itemH - 6.0f * uiScale};
        bool hovered = CheckCollisionPointRec(mousePos, rec);
        if (hovered) state.pauseSelected = i;
        bool selected = (state.pauseSelected == i);

        Vector2 measured = MeasureTextEx(sans.font, items[i], itemFont, 1.8f);
        float textX = (viewW - measured.x) * 0.5f;
        float textY = rec.y + (rec.height - measured.y) * 0.5f;
        Color textCol = selected ? WHITE : PAUSE_ITEM_IDLE;
        DrawTextEx(sans.font, items[i], {textX, textY}, itemFont, 1.8f, textCol);

        if (selected) {
            float underY = textY + measured.y + 4.0f * uiScale;
            DrawLineEx({textX - 10.0f * uiScale, underY},
                       {textX + measured.x + 10.0f * uiScale, underY},
                       1.6f * uiScale, WHITE);
            DrawCircle((int)(textX - 20.0f * uiScale),
                       (int)(textY + measured.y * 0.5f),
                       4.0f * uiScale, PAUSE_DOT);
        }

        bool clicked = hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        bool confirmed = selected && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE));
        if (clicked || confirmed) {
            picked = i;
        }
    }

    if (picked < 0) return;

    string choice = items[picked];
    if (choice == "RESUME") {
        setMazePaused(state, audio, false);
    } else if (choice == "TUTORIAL" && callbacks.onOpenTutorial) {
        if (!callbacks.onOpenTutorial()) state.externalWindowClosed = true;
    } else if (choice == "RESTART LEVEL") {
        setMazePaused(state, audio, false);
        if (onRestartLevel) onRestartLevel(state, audio);
    } else if (choice == "MAIN MENU") {
        state.paused = false;
        state.returnToMenu = true;
    } else if (choice == "EXIT GAME") {
        state.paused = false;
        state.exitGameRequested = true;
    }
}
