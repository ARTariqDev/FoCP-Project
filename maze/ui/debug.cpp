#include "debug.hpp"
#include "../gameplay/physics.hpp"

#include <cmath>

using namespace std;

// Debug sidebar colors (Ctrl+D)
const Color DBG_PANEL_BG = {14, 12, 20, 240};
const Color DBG_PANEL_BORDER = {150, 50, 60, 240};
const Color DBG_HEADER = {255, 110, 110, 255};
const Color DBG_SUBHEADER = {170, 165, 185, 255};
const Color DBG_SEPARATOR = {70, 45, 55, 200};

const ButtonColors DBG_NAV_BTN = {
    {45, 36, 58, 255}, {72, 56, 90, 255}, {95, 70, 115, 255}, {125, 100, 145, 230}, WHITE
};
const ButtonColors DBG_LEVEL_ACTIVE = {
    {155, 48, 56, 255}, {175, 58, 66, 255}, {195, 68, 76, 255},
    {245, 195, 125, 255}, {255, 240, 200, 255}
};
const ButtonColors DBG_LEVEL_IDLE = {
    {38, 32, 50, 255}, {68, 54, 86, 255}, {195, 68, 76, 255},
    {100, 84, 120, 215}, {215, 210, 225, 255}
};
const ButtonColors DBG_RESET_SPEED_BTN = {
    {40, 34, 52, 255}, {68, 55, 78, 255}, {85, 68, 95, 255}, {110, 90, 125, 230}, WHITE
};
const ButtonColors DBG_REGEN_BTN = {
    {105, 32, 42, 255}, {145, 42, 52, 255}, {170, 45, 55, 255}, {220, 110, 115, 240}, WHITE
};
const ButtonColors DBG_ALERT_BTN = {
    {105, 68, 24, 255}, {145, 92, 32, 255}, {175, 112, 38, 255}, {235, 175, 85, 235}, WHITE
};
const ButtonColors DBG_TIMER_BTN = {
    {38, 52, 62, 255}, {54, 76, 92, 255}, {70, 95, 115, 255}, {110, 165, 195, 230}, WHITE
};
const ButtonColors DBG_RHYTHM_BTN = {
    {75, 28, 55, 255}, {110, 40, 80, 255}, {135, 50, 98, 255}, {200, 110, 165, 230}, WHITE
};
const ButtonColors DBG_PENALTY_BTN = {
    {78, 35, 28, 255}, {115, 50, 38, 255}, {140, 62, 48, 255}, {215, 125, 95, 230}, WHITE
};
const ButtonColors DBG_SKIP_LVL_BTN = {
    {26, 78, 48, 255}, {38, 112, 68, 255}, {50, 140, 86, 255}, {110, 240, 175, 240}, WHITE
};

static void drawDebugText(const CleanFont& uiFont, const char* text, float x, float y,
                          float size, Color color) {
    DrawTextEx(uiFont.font, text, {x, y}, size, 1.0f, color);
}

// =============================================================================
// Layout & slider input
// =============================================================================

DebugLayout buildDebugLayout(int viewW, int viewH, float uiScale) {
    DebugLayout layout;
    float panelW = 325.0f * uiScale;
    layout.pad = 18.0f * uiScale;
    layout.panel = {viewW - panelW - layout.pad, layout.pad, panelW, viewH - layout.pad * 2.0f};

    layout.innerX = layout.panel.x + 18.0f * uiScale;
    layout.innerW = layout.panel.width - 36.0f * uiScale;

    float btnGap = 8.0f * uiScale;
    float halfW = (layout.innerW - btnGap) * 0.5f;

    layout.prevLvlBtn = {layout.innerX, layout.panel.y + 78.0f * uiScale, halfW, 30.0f * uiScale};
    layout.nextLvlBtn = {
        layout.innerX + halfW + btnGap, layout.panel.y + 78.0f * uiScale, halfW, 30.0f * uiScale
    };

    layout.gridTopY = layout.prevLvlBtn.y + layout.prevLvlBtn.height + 24.0f * uiScale;
    layout.cellGap = 6.0f * uiScale;
    layout.lvlBtnW = (layout.innerW - layout.cellGap * 4.0f) / 5.0f;
    layout.lvlBtnH = 26.0f * uiScale;
    float gridBottomY = layout.gridTopY + layout.lvlBtnH * 2.0f + layout.cellGap;

    layout.speedTrack = {layout.innerX, gridBottomY + 34.0f * uiScale, layout.innerW, 10.0f * uiScale};
    layout.speedHitbox = {
        layout.speedTrack.x - 10.0f * uiScale,
        layout.speedTrack.y - 14.0f * uiScale,
        layout.speedTrack.width + 20.0f * uiScale,
        layout.speedTrack.height + 28.0f * uiScale
    };

    layout.resetSpeedBtn = {
        layout.innerX, layout.speedTrack.y + 20.0f * uiScale, layout.innerW, 28.0f * uiScale
    };
    layout.regenBtn = {
        layout.innerX, layout.resetSpeedBtn.y + layout.resetSpeedBtn.height + btnGap,
        layout.innerW, 32.0f * uiScale
    };
    layout.alertBtn = {
        layout.innerX, layout.regenBtn.y + layout.regenBtn.height + btnGap,
        layout.innerW, 32.0f * uiScale
    };
    layout.timerBtn = {
        layout.innerX, layout.alertBtn.y + layout.alertBtn.height + btnGap,
        layout.innerW, 30.0f * uiScale
    };

    float testY = layout.timerBtn.y + layout.timerBtn.height + btnGap;
    layout.testRhythmBtn = {layout.innerX, testY, halfW, 28.0f * uiScale};
    layout.testPenaltyBtn = {layout.innerX + halfW + btnGap, testY, halfW, 28.0f * uiScale};
    layout.skipLevelBtn = {
        layout.innerX, layout.testRhythmBtn.y + layout.testRhythmBtn.height + btnGap,
        layout.innerW, 30.0f * uiScale
    };
    return layout;
}

void handleDebugSliderInput(MazeGameState& state, const DebugLayout& layout, Vector2 mousePos) {
    if (!state.debugMode) {
        state.draggingSpeedSlider = false;
        return;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(mousePos, layout.speedHitbox)) {
        state.draggingSpeedSlider = true;
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        state.draggingSpeedSlider = false;
    }
    if (state.draggingSpeedSlider) {
        float t = clampf((mousePos.x - layout.speedTrack.x) / layout.speedTrack.width, 0.0f, 1.0f);
        state.player.speed = DEBUG_SPEED_MIN + t * (DEBUG_SPEED_MAX - DEBUG_SPEED_MIN);
    }
}

// =============================================================================
// World-space debug overlays
// =============================================================================

static void drawMonsterVisionCone(const MazeGameState& state) {
    Vector2 monsterPos = state.monster.getPos();
    float centerRad = 0.0f;
    if (state.monster.getFacing() == MonsterFacing::DOWN) centerRad = 1.5707963f;
    else if (state.monster.getFacing() == MonsterFacing::LEFT) centerRad = 3.1415926f;
    else if (state.monster.getFacing() == MonsterFacing::UP) centerRad = -1.5707963f;

    float halfRad = state.levelCfg.visionHalfAngleDeg * (3.14159265f / 180.0f);
    float coneRadius = state.levelCfg.losRangeTiles * TILE_SIZE;
    Color fill = state.monsterHasLos ? Color{255, 70, 75, 42} : Color{255, 200, 75, 34};
    Color edge = state.monsterHasLos ? Color{255, 85, 90, 200} : Color{255, 200, 75, 165};

    Vector2 prevPt = {
        monsterPos.x + cosf(centerRad - halfRad) * coneRadius,
        monsterPos.y + sinf(centerRad - halfRad) * coneRadius
    };
    DrawLineEx(monsterPos, prevPt, 2.0f, edge);

    const int segments = 20;
    for (int i = 1; i <= segments; i++) {
        float angle = (centerRad - halfRad) + (2.0f * halfRad) * (i / (float)segments);
        Vector2 curPt = {
            monsterPos.x + cosf(angle) * coneRadius,
            monsterPos.y + sinf(angle) * coneRadius
        };
        DrawTriangle(monsterPos, curPt, prevPt, fill);
        DrawLineEx(prevPt, curPt, 2.0f, edge);
        prevPt = curPt;
    }
    DrawLineEx(monsterPos, prevPt, 2.0f, edge);

    // Hearing & chase-break rings
    DrawCircleLines((int)monsterPos.x, (int)monsterPos.y,
                    state.levelCfg.closeSenseWalkTiles * TILE_SIZE, {255, 155, 75, 150});
    DrawCircleLines((int)monsterPos.x, (int)monsterPos.y,
                    state.levelCfg.closeSenseSprintTiles * TILE_SIZE,
                    state.player.sprinting ? Color{255, 95, 55, 210} : Color{255, 115, 65, 80});
    DrawCircleLines((int)monsterPos.x, (int)monsterPos.y,
                    state.levelCfg.chaseBreakRadiusTiles * TILE_SIZE,
                    state.monster.getState() == MonsterState::CHASE
                        ? Color{255, 70, 80, 210}
                        : Color{255, 85, 90, 95});
}

void drawDebugWorldOverlays(const MazeGameState& state) {
    if (!state.debugMode) return;

    bool exitUnlocked = state.isExitUnlocked();
    GridPos start = state.maze.getStart();
    GridPos exitCell = state.maze.getExit();

    // Start, exit, and chest tile outlines
    DrawRectangleLinesEx(
        {start.col * TILE_SIZE + 2, start.row * TILE_SIZE + 2, TILE_SIZE - 4, TILE_SIZE - 4},
        3.0f, {80, 185, 255, 230}
    );
    DrawRectangleLinesEx(
        {exitCell.col * TILE_SIZE + 2, exitCell.row * TILE_SIZE + 2, TILE_SIZE - 4, TILE_SIZE - 4},
        3.0f, exitUnlocked ? Color{90, 255, 190, 240} : Color{255, 80, 90, 245}
    );

    for (int row = 0; row < state.maze.getRows(); row++) {
        for (int col = 0; col < state.maze.getCols(); col++) {
            if (state.maze.at(row, col) == Cell::CHEST) {
                DrawRectangleLinesEx(
                    {col * TILE_SIZE + 4, row * TILE_SIZE + 4, TILE_SIZE - 8, TILE_SIZE - 8},
                    3.0f, {255, 200, 75, 235}
                );
            }
        }
    }

    // Monster BFS path
    const vector<GridPos>& path = state.monster.getPath();
    Color pathCol = {180, 130, 255, 210};
    if (state.monster.getState() == MonsterState::LURE) pathCol = {120, 235, 255, 230};
    else if (state.monster.getState() == MonsterState::CHASE) pathCol = {255, 70, 80, 235};
    else if (state.monster.getState() == MonsterState::ALERTED) pathCol = {255, 175, 65, 230};

    int startIdx = (int)state.monster.getPathIndex();
    for (int i = startIdx; i + 1 < (int)path.size(); i++) {
        DrawLineEx(cellCenter(path[i]), cellCenter(path[i + 1]), 4.0f, pathCol);
    }
    if (startIdx < (int)path.size()) {
        DrawLineEx(state.monster.getPos(), cellCenter(path[startIdx]), 4.0f, pathCol);
    }
    Vector2 goalPos = cellCenter(state.monster.getTargetCell());
    DrawCircle((int)goalPos.x, (int)goalPos.y, 8.0f, pathCol);

    // Search ring around player
    DrawCircleLines((int)state.player.pos.x, (int)state.player.pos.y,
                    state.levelCfg.searchMaxRadiusTiles * TILE_SIZE, {180, 125, 255, 175});
    DrawCircleLines((int)state.player.pos.x, (int)state.player.pos.y,
                    state.levelCfg.searchMinRadiusTiles * TILE_SIZE, {180, 125, 255, 95});

    drawMonsterVisionCone(state);

    // Line-of-sight ray & player hitbox
    Color rayCol = state.monsterHasLos ? Color{255, 70, 70, 220} : Color{150, 150, 170, 95};
    DrawLineEx(state.monster.getPos(), state.player.pos, 2.5f, rayCol);
    DrawRectangleLinesEx(
        {state.player.pos.x - state.player.halfW,
         state.player.pos.y - state.player.halfH,
         state.player.halfW * 2,
         state.player.halfH * 2},
        2.5f, {80, 255, 110, 240}
    );
}

// =============================================================================
// Debug sidebar UI
// =============================================================================

static GridPos findAlertTarget(const MazeGameState& state) {
    for (int row = 1; row < state.maze.getRows() - 1; row++) {
        for (int col = 1; col < state.maze.getCols() - 1; col++) {
            if (state.maze.at(row, col) == Cell::CHEST) {
                return {row, col};
            }
        }
    }
    return {
        (int)floorf(state.player.pos.y / TILE_SIZE),
        (int)floorf(state.player.pos.x / TILE_SIZE)
    };
}

static void drawDebugLiveStats(const MazeGameState& state, const DebugLayout& layout,
                               const CleanFont& uiFont, float startY,
                               int smallFont, float uiScale) {
    float step = 21.0f * uiScale;
    int playerRow = (int)floorf(state.player.pos.y / TILE_SIZE);
    int playerCol = (int)floorf(state.player.pos.x / TILE_SIZE);
    bool unlocked = state.isExitUnlocked();

    DrawLineEx({layout.innerX, startY - 10.0f * uiScale},
               {layout.innerX + layout.innerW, startY - 10.0f * uiScale},
               minScaled(1.0f, uiScale, 1.0f), DBG_SEPARATOR);

    Color stateCol = {180, 150, 240, 255};
    if (state.monster.getState() == MonsterState::LURE) stateCol = {125, 235, 255, 255};
    else if (state.monster.getState() == MonsterState::CHASE) stateCol = {255, 85, 90, 255};
    else if (state.monster.getState() == MonsterState::ALERTED) stateCol = {255, 185, 75, 255};

    int totalSec = (int)floorf(state.timeElapsed);
    if (totalSec < 0) totalSec = 0;

    int x = (int)layout.innerX;
    drawDebugText(uiFont, TextFormat("FPS: %d  |  Elapsed: %02d:%02d%s",
                                     GetFPS(), totalSec / 60, totalSec % 60,
                                     state.timerPaused ? " [P]" : ""),
                  (float)x, startY, (float)smallFont, {190, 210, 195, 255});

    const char* boostTag = (state.monsterSpeedBoostTimer > 0.0f)
        ? TextFormat(" [BOOST %.1fs]", state.monsterSpeedBoostTimer)
        : "";
    drawDebugText(uiFont, TextFormat("Monster: %s%s%s",
                                     Monster::stateName(state.monster.getState()),
                                     state.monsterHasLos ? " [LOS]" : "",
                                     boostTag),
                  (float)x, startY + step, (float)smallFont,
                  (state.monsterSpeedBoostTimer > 0.0f) ? Color{255, 130, 80, 255} : stateCol);

    float spdMult = (state.monsterSpeedBoostTimer > 0.0f) ? MONSTER_FAIL_BOOST_MULT : 1.0f;
    drawDebugText(uiFont, TextFormat("M-Spd: %.0f / %.0f / %.0f",
                                     state.levelCfg.monsterSearchSpeed * spdMult,
                                     state.levelCfg.monsterInvestigateSpeed * spdMult,
                                     state.levelCfg.monsterChaseSpeed * spdMult),
                  (float)x, startY + step * 2, (float)smallFont,
                  (state.monsterSpeedBoostTimer > 0.0f) ? Color{255, 150, 95, 255} : Color{215, 180, 185, 255});

    drawDebugText(uiFont, TextFormat("BFS Ring: %.0f-%.0ft | Hear: %.1f/%.1ft",
                                     state.levelCfg.searchMinRadiusTiles,
                                     state.levelCfg.searchMaxRadiusTiles,
                                     state.levelCfg.closeSenseWalkTiles,
                                     state.levelCfg.closeSenseSprintTiles),
                  (float)x, startY + step * 3, (float)smallFont, {195, 150, 255, 255});

    const char* lureTag = state.activeLure.active
        ? TextFormat("(%.1fs)", state.activeLure.timer)
        : "";
    drawDebugText(uiFont, TextFormat("Lures: %d%s  |  Stam: %.0f%%",
                                     state.luresRemaining, lureTag, state.player.stamina),
                  (float)x, startY + step * 4, (float)smallFont, {140, 230, 245, 255});

    drawDebugText(uiFont, TextFormat("Grid: %dx%d  (Loops: %d)",
                                     state.maze.getRows(), state.maze.getCols(), state.maze.getLoopsAdded()),
                  (float)x, startY + step * 5, (float)smallFont, {195, 190, 210, 255});

    drawDebugText(uiFont, TextFormat("Player: (%d,%d)  Exit: (%d,%d)",
                                     playerRow, playerCol,
                                     state.maze.getExit().row, state.maze.getExit().col),
                  (float)x, startY + step * 6, (float)smallFont, {110, 245, 140, 255});

    Color keysCol = unlocked ? Color{100, 255, 195, 255} : Color{255, 195, 95, 255};
    drawDebugText(uiFont, TextFormat("Keys: %d/%d  (%s)",
                                     state.keysCollected, state.maze.getTotalChests(),
                                     unlocked ? "OPEN" : "LOCKED"),
                  (float)x, startY + step * 7, (float)smallFont, keysCol);
}

void drawDebugSidebar(MazeGameState& state, MazeAudio& audio, const MazeCallbacks& callbacks,
                      const CleanFont& uiFont, const DebugLayout& layout,
                      float uiScale, Vector2 mousePos,
                      void (*onLoadLevel)(MazeGameState&, MazeAudio&, int)) {
    DrawRectangleRec(layout.panel, DBG_PANEL_BG);
    DrawRectangleLinesEx(layout.panel, minScaled(1.5f, uiScale, 1.5f), DBG_PANEL_BORDER);

    int h1Font = (int)roundf(22.0f * uiScale);
    int labelFont = (int)roundf(15.0f * uiScale);
    int smallFont = (int)roundf(13.0f * uiScale);
    float sepThick = minScaled(1.0f, uiScale, 1.0f);

    drawDebugText(uiFont, TextFormat("DEBUG MODE (LVL %d/%d)", state.currentLevel, MAX_LEVELS),
                  layout.innerX, layout.panel.y + 16.0f * uiScale, (float)h1Font, DBG_HEADER);
    drawDebugText(uiFont, "Ctrl+D to close  |  Space: Lure",
                  layout.innerX, layout.panel.y + 44.0f * uiScale,
                  (float)smallFont, DBG_SUBHEADER);
    DrawLineEx({layout.innerX, layout.panel.y + 70.0f * uiScale},
               {layout.innerX + layout.innerW, layout.panel.y + 70.0f * uiScale},
               sepThick, DBG_SEPARATOR);

    // Level navigation buttons
    if (drawButton(layout.prevLvlBtn, "< Prev Lvl", smallFont, uiScale, mousePos,
                   DBG_NAV_BTN, uiFont)) {
        int prevLvl = (state.currentLevel > 1) ? state.currentLevel - 1 : MAX_LEVELS;
        onLoadLevel(state, audio, prevLvl);
    }
    if (drawButton(layout.nextLvlBtn, "Next Lvl >", smallFont, uiScale, mousePos,
                   DBG_NAV_BTN, uiFont)) {
        int nextLvl = (state.currentLevel < MAX_LEVELS) ? state.currentLevel + 1 : 1;
        onLoadLevel(state, audio, nextLvl);
    }

    // 1..10 quick jump grid
    drawDebugText(uiFont, "Jump to Level (Keys 1-9, 0=10):",
                  layout.innerX, layout.gridTopY - 18.0f * uiScale,
                  (float)smallFont, {205, 195, 215, 255});
    for (int lvl = 1; lvl <= MAX_LEVELS; lvl++) {
        int row = (lvl - 1) / 5;
        int col = (lvl - 1) % 5;
        Rectangle btn = {
            layout.innerX + col * (layout.lvlBtnW + layout.cellGap),
            layout.gridTopY + row * (layout.lvlBtnH + layout.cellGap),
            layout.lvlBtnW,
            layout.lvlBtnH
        };
        const ButtonColors& style = (lvl == state.currentLevel)
            ? DBG_LEVEL_ACTIVE
            : DBG_LEVEL_IDLE;
        if (drawButton(btn, TextFormat("%d", lvl), smallFont, uiScale, mousePos, style, uiFont)) {
            onLoadLevel(state, audio, lvl);
        }
    }

    // Speed slider
    drawDebugText(uiFont, TextFormat("Walk Speed: %.0f px/s", state.player.speed),
                  layout.innerX, layout.speedTrack.y - 24.0f * uiScale,
                  (float)labelFont, {235, 215, 180, 255});
    float frac = clampf((state.player.speed - DEBUG_SPEED_MIN) / (DEBUG_SPEED_MAX - DEBUG_SPEED_MIN),
                        0.0f, 1.0f);
    DrawRectangleRounded(layout.speedTrack, 0.5f, 6, {42, 38, 54, 255});
    DrawRectangleRounded({layout.speedTrack.x, layout.speedTrack.y,
                          layout.speedTrack.width * frac, layout.speedTrack.height},
                         0.5f, 6, {195, 65, 75, 255});
    float knobX = layout.speedTrack.x + layout.speedTrack.width * frac;
    float knobY = layout.speedTrack.y + layout.speedTrack.height * 0.5f;
    float knobR = (state.draggingSpeedSlider ? 10.5f : 9.0f) * uiScale;
    DrawCircle((int)knobX, (int)knobY, knobR, {240, 210, 155, 255});
    DrawCircleLines((int)knobX, (int)knobY, knobR, {25, 18, 28, 255});

    // Action buttons
    if (drawButton(layout.resetSpeedBtn, "Reset Speed (180)", smallFont, uiScale, mousePos,
                   DBG_RESET_SPEED_BTN, uiFont)) {
        state.player.speed = DEFAULT_WALK_SPEED;
    }
    if (drawButton(layout.regenBtn, "Generate New Maze", labelFont, uiScale, mousePos,
                   DBG_REGEN_BTN, uiFont)) {
        onLoadLevel(state, audio, state.currentLevel);
    }
    if (drawButton(layout.alertBtn, "Simulate Chest Alert", smallFont, uiScale, mousePos,
                   DBG_ALERT_BTN, uiFont)) {
        GridPos target = findAlertTarget(state);
        state.monster.triggerAlert(target);
        state.showBanner(TextFormat("DEBUG: Monster ALERTED to (%d, %d)!", target.row, target.col),
                         {255, 185, 75, 255}, 3.0f);
    }
    if (drawButton(layout.timerBtn, state.timerPaused ? "Resume Timer" : "Pause Timer",
                   smallFont, uiScale, mousePos, DBG_TIMER_BTN, uiFont)) {
        state.timerPaused = !state.timerPaused;
    }

    float lastBottom = layout.timerBtn.y + layout.timerBtn.height;
    if (callbacks.onChestChallenge || callbacks.onPenaltyChallenge) {
        if (callbacks.onChestChallenge &&
            drawButton(layout.testRhythmBtn, "Test Rhythm", smallFont, uiScale, mousePos,
                       DBG_RHYTHM_BTN, uiFont)) {
            PauseMusicStream(audio.ambience);
            StopSound(audio.lureActive);
            callbacks.onChestChallenge(state.currentLevel, state.keysCollected,
                                        &state.externalWindowClosed);
            ResumeMusicStream(audio.ambience);
        }
        if (callbacks.onPenaltyChallenge &&
            drawButton(layout.testPenaltyBtn, "Test Penalty", smallFont, uiScale, mousePos,
                       DBG_PENALTY_BTN, uiFont)) {
            PauseMusicStream(audio.ambience);
            StopSound(audio.lureActive);
            callbacks.onPenaltyChallenge(state.currentLevel, &state.externalWindowClosed);
            ResumeMusicStream(audio.ambience);
        }
        lastBottom = layout.testRhythmBtn.y + layout.testRhythmBtn.height;
    }

    if (drawButton(layout.skipLevelBtn, "Skip Level (Win)", smallFont, uiScale, mousePos,
                   DBG_SKIP_LVL_BTN, uiFont)) {
        debugSkipCurrentLevel(state, audio, callbacks);
    }
    lastBottom = layout.skipLevelBtn.y + layout.skipLevelBtn.height;

    drawDebugLiveStats(state, layout, uiFont, lastBottom + 18.0f * uiScale, smallFont, uiScale);
}
