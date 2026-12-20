#include "render.hpp"

#include <cmath>

using namespace std;

// Render colors & jumpscare feel
const int WALL_SHADOW_H = 9;
const Color WALL_SHADOW_COL = {0, 0, 0, 82};
const Color LOCKED_EXIT_TINT = {125, 72, 78, 255};
const Color LOCKED_EXIT_BAR = {45, 22, 26, 235};
const Color LOCKED_PADLOCK_BODY = {175, 45, 55, 255};
const Color LOCKED_PADLOCK_RING = {210, 120, 125, 255};

const Color LURE_RING_COL = {130, 225, 240, 255};
const Color LURE_GLOW_COL = {150, 230, 240, 55};
const Color LURE_TIMER_COL = {170, 245, 255, 255};

const Color PLAYER_GLOW_COL = {255, 190, 95, 42};
const Color ENTITY_SHADOW_COL = {0, 0, 0, 120};
const Color MONSTER_SHADOW_COL = {0, 0, 0, 140};

const Color AURA_SEARCHING = {180, 30, 40, 45};
const Color AURA_CHASE = {240, 35, 45, 95};
const Color AURA_LURE = {110, 215, 240, 70};
const Color AURA_ALERTED = {240, 155, 45, 75};

// =============================================================================
// World tiles, lure, and character sprites
// =============================================================================

static void drawLockedExitTile(int row, int col, const Texture2D& exitTex) {
    drawTile(exitTex, row, col, LOCKED_EXIT_TINT);

    float x0 = col * TILE_SIZE;
    float y0 = row * TILE_SIZE;
    float centerX = x0 + TILE_SIZE * 0.5f;
    float centerY = y0 + TILE_SIZE * 0.5f;

    DrawLineEx({x0 + 6, y0 + 6},
               {x0 + TILE_SIZE - 6, y0 + TILE_SIZE - 6},
               4.0f, LOCKED_EXIT_BAR);
    DrawLineEx({x0 + TILE_SIZE - 6, y0 + 6},
               {x0 + 6, y0 + TILE_SIZE - 6},
               4.0f, LOCKED_EXIT_BAR);

    DrawRectangle((int)(centerX - 8), (int)(centerY - 6), 16, 14, LOCKED_PADLOCK_BODY);
    DrawCircleLines((int)centerX, (int)(centerY - 8), 6.0f, LOCKED_PADLOCK_RING);
}

void drawMazeTiles(const Maze& maze, const MazeTextures& textures, const ViewBounds& view,
                   bool exitUnlocked, float pulse,
                   GridPos failedChest, float chestCooldown, const CleanFont& uiFont) {
    for (int row = view.startRow; row <= view.endRow; row++) {
        for (int col = view.startCol; col <= view.endCol; col++) {
            Cell cell = maze.at(row, col);
            bool wallAbove = (maze.at(row - 1, col) == Cell::WALL);

            if (cell == Cell::WALL) {
                drawTile(textures.wall, row, col);
            } else if (cell == Cell::FLOOR) {
                drawTile(textures.floor, row, col);
                if (wallAbove) {
                    DrawRectangle((int)(col * TILE_SIZE), (int)(row * TILE_SIZE),
                                  (int)TILE_SIZE, WALL_SHADOW_H, WALL_SHADOW_COL);
                }
            } else if (cell == Cell::CHEST) {
                drawTile(textures.floor, row, col);
                if (wallAbove) {
                    DrawRectangle((int)(col * TILE_SIZE), (int)(row * TILE_SIZE),
                                  (int)TILE_SIZE, WALL_SHADOW_H, WALL_SHADOW_COL);
                }
                bool sealed = (chestCooldown > 0.0f && failedChest.row == row && failedChest.col == col);
                drawTile(textures.chest, row, col,
                         sealed ? Color{170, 75, 80, 255} : WHITE, CHEST_DRAW_SCALE);
                if (sealed) {
                    const char* label = TextFormat("%.1fs", chestCooldown);
                    Vector2 sz = MeasureTextEx(uiFont.font, label, 15.0f, 1.0f);
                    float cx = (col + 0.5f) * TILE_SIZE - sz.x * 0.5f;
                    float cy = row * TILE_SIZE - 8.0f;
                    DrawRectangle((int)(cx - 4.0f), (int)(cy - 2.0f),
                                  (int)(sz.x + 8.0f), (int)(sz.y + 4.0f), {14, 6, 8, 225});
                    DrawTextEx(uiFont.font, label, {cx, cy}, 15.0f, 1.0f, {255, 105, 105, 255});
                }
            } else if (cell == Cell::EXIT) {
                if (exitUnlocked) {
                    unsigned char glow = (unsigned char)(215 + 40 * pulse);
                    drawTile(textures.exit, row, col, {glow, 255, glow, 255});
                } else {
                    drawLockedExitTile(row, col, textures.exit);
                }
            }
        }
    }
}

void drawActiveLure(const ActiveLure& lure, const MazeTextures& textures,
                    const CleanFont& uiFont, float timeSec) {
    if (!lure.active) return;

    for (int wave = 0; wave < 3; wave++) {
        float phase = fmodf(timeSec * 1.4f + wave * 0.333f, 1.0f);
        float radius = TILE_SIZE * (0.35f + phase * 2.4f);
        Color ring = LURE_RING_COL;
        ring.a = (unsigned char)((1.0f - phase) * 195.0f);
        DrawCircleLines((int)lure.pos.x, (int)lure.pos.y, radius, ring);
    }

    drawCircleGradientCompat(lure.pos, TILE_SIZE * 0.85f, LURE_GLOW_COL, BLANK);
    drawTile(textures.lure, lure.cell.row, lure.cell.col, WHITE, LURE_DRAW_SCALE);

    float shownTime = lure.timer > 0.0f ? lure.timer : 0.0f;
    const char* timerText = TextFormat("%.1fs", shownTime);
    Vector2 textSize = MeasureTextEx(uiFont.font, timerText, 14.0f, 1.0f);
    DrawTextEx(uiFont.font, timerText,
               {lure.pos.x - textSize.x * 0.5f, lure.pos.y - TILE_SIZE * 0.52f},
               14.0f, 1.0f, LURE_TIMER_COL);
}

static int playerFacingToRow(Facing facing, bool& flipX) {
    flipX = false;
    if (facing == Facing::UP) return 1;
    if (facing == Facing::RIGHT) return 2;
    if (facing == Facing::LEFT) {
        flipX = true;
        return 2;
    }
    return 0;
}

static int monsterFacingToRow(MonsterFacing facing, bool& flipX) {
    flipX = false;
    if (facing == MonsterFacing::UP) return 1;
    if (facing == MonsterFacing::RIGHT) return 2;
    if (facing == MonsterFacing::LEFT) {
        flipX = true;
        return 2;
    }
    return 0;
}

void drawPlayerSprite(const Player& player, const MazeTextures& textures, float lanternFlicker) {
    const Texture2D& sheet = (player.sprinting && player.moving)
        ? textures.playerRunSheet
        : textures.playerSheet;
    float cellW = (float)sheet.width / SHEET_COLS;
    float cellH = (float)sheet.height / SHEET_ROWS;

    bool flipX = false;
    int row = playerFacingToRow(player.facing, flipX);

    float size = TILE_SIZE * PLAYER_DRAW_SCALE;
    Rectangle src = {player.animFrame * cellW, row * cellH, flipX ? -cellW : cellW, cellH};
    Rectangle dst = {
        player.pos.x - size * 0.5f,
        player.pos.y + player.halfH - size + 2.0f,
        size,
        size
    };

    drawCircleGradientCompat(player.pos, TILE_SIZE * 1.55f * lanternFlicker,
                             PLAYER_GLOW_COL, BLANK);
    DrawEllipse((int)player.pos.x,
                (int)(player.pos.y + player.halfH - 2.0f),
                player.sprinting ? 16.0f : 14.0f,
                5.0f,
                ENTITY_SHADOW_COL);
    DrawTexturePro(sheet, src, dst, {0.0f, 0.0f}, 0.0f, WHITE);
}

static int getMonsterStageForLevel(int level) {
    int stage = (level - 1) / 2;
    if (stage < 0) stage = 0;
    if (stage >= MONSTER_STAGE_COUNT) stage = MONSTER_STAGE_COUNT - 1;
    return stage;
}

void drawMonsterSprite(const Monster& monster, int level, const MazeTextures& textures) {
    int stage = getMonsterStageForLevel(level);
    const Texture2D& sheet = textures.monsterSheets[stage];

    Vector2 pos = monster.getPos();
    float cellW = (float)sheet.width / SHEET_COLS;
    float cellH = (float)sheet.height / SHEET_ROWS;

    bool flipX = false;
    int row = monsterFacingToRow(monster.getFacing(), flipX);

    float size = TILE_SIZE * MONSTER_DRAW_SCALE;
    Rectangle src = {monster.getAnimFrame() * cellW, row * cellH, flipX ? -cellW : cellW, cellH};
    Rectangle dst = {pos.x - size * 0.5f, pos.y + 20.0f - size, size, size};

    Color aura = AURA_SEARCHING;
    if (monster.getState() == MonsterState::CHASE) aura = AURA_CHASE;
    else if (monster.getState() == MonsterState::LURE) aura = AURA_LURE;
    else if (monster.getState() == MonsterState::ALERTED) aura = AURA_ALERTED;

    drawCircleGradientCompat(pos, TILE_SIZE * 1.15f, aura, BLANK);
    DrawEllipse((int)pos.x, (int)(pos.y + 18.0f), 17.0f, 6.0f, MONSTER_SHADOW_COL);
    DrawTexturePro(sheet, src, dst, {0.0f, 0.0f}, 0.0f, WHITE);
}

// =============================================================================
// Fullscreen effects: lantern darkness, jumpscare, end overlays
// =============================================================================

void drawLanternOverlay(const MazeGameState& state, const MazeTextures& textures,
                        int viewW, int viewH, float uiScale, float timeSec) {
    if (!state.lanternEnabled || state.debugMode || state.phase != GamePhase::PLAYING) {
        return;
    }

    Vector2 playerScreen = GetWorldToScreen2D(state.player.pos, state.camera);
    float maxSide = (float)(viewW > viewH ? viewW : viewH);
    float overlaySize = maxSide * LANTERN_OVERLAY_SCALE;
    float left = playerScreen.x - overlaySize * 0.5f;
    float top = playerScreen.y - overlaySize * 0.5f;
    float right = left + overlaySize;
    float bottom = top + overlaySize;

    Rectangle src = {
        0.0f,
        0.0f,
        (float)textures.lanternOverlay.width,
        (float)textures.lanternOverlay.height
    };
    DrawTexturePro(textures.lanternOverlay, src,
                   {left, top, overlaySize, overlaySize}, {0.0f, 0.0f}, 0.0f, WHITE);

    // Fill edges outside the circular lantern texture
    if (top > 0.0f) {
        DrawRectangle(0, 0, viewW, (int)ceilf(top), DARKNESS_EDGE);
    }
    if (bottom < viewH) {
        DrawRectangle(0, (int)floorf(bottom), viewW, viewH - (int)floorf(bottom), DARKNESS_EDGE);
    }
    if (left > 0.0f) {
        int y0 = (int)(top > 0.0f ? top : 0.0f);
        float y1 = bottom < viewH ? bottom : (float)viewH;
        DrawRectangle(0, y0, (int)ceilf(left), (int)ceilf(y1 - y0), DARKNESS_EDGE);
    }
    if (right < viewW) {
        int y0 = (int)(top > 0.0f ? top : 0.0f);
        float y1 = bottom < viewH ? bottom : (float)viewH;
        DrawRectangle((int)floorf(right), y0,
                      viewW - (int)floorf(right), (int)ceilf(y1 - y0), DARKNESS_EDGE);
    }

    // Pulsing red vignette when the monster is close or chasing
    float dx = state.monster.getPos().x - state.player.pos.x;
    float dy = state.monster.getPos().y - state.player.pos.y;
    float distTiles = sqrtf(dx * dx + dy * dy) / TILE_SIZE;
    bool chasing = (state.monster.getState() == MonsterState::CHASE);

    if (chasing || distTiles < DANGER_BORDER_DIST_TILES) {
        float strength = chasing
            ? (0.55f + 0.45f * sinf(timeSec * 9.0f))
            : (clampf(1.0f - distTiles / DANGER_BORDER_DIST_TILES, 0.0f, 1.0f) * 0.6f);
        Color borderCol = {185, 20, 30, (unsigned char)(strength * 115.0f)};
        DrawRectangleLinesEx({0, 0, (float)viewW, (float)viewH}, 10.0f * uiScale, borderCol);
    }
}

void drawJumpscareScreen(const MazeGameState& state, const MazeTextures& textures,
                         int viewW, int viewH, float uiScale) {
    float elapsed = JUMPSCARE_DURATION - state.jumpscareTimer;
    float progress = clampf(elapsed / JUMPSCARE_DURATION, 0.0f, 1.0f);

    int stage = getMonsterStageForLevel(state.currentLevel);
    bool useFrame2 = (elapsed >= 0.14f) && (((int)(elapsed * 22.0f) % 5) != 0);
    const Texture2D& tex = useFrame2 ? textures.jumpscare2[stage] : textures.jumpscare1[stage];

    float zoom = 0.92f + 0.34f * clampf(progress * 2.2f, 0.0f, 1.0f);
    float shakeAmp = (1.0f - progress * 0.45f) * 28.0f * uiScale;
    float shakeX = GetRandomValue(-100, 100) * 0.01f * shakeAmp;
    float shakeY = GetRandomValue(-100, 100) * 0.01f * shakeAmp;

    float fitW = (float)viewW / tex.width;
    float fitH = (float)viewH / tex.height;
    float scale = (fitW > fitH ? fitW : fitH) * zoom;
    float drawW = tex.width * scale;
    float drawH = tex.height * scale;

    DrawRectangle(0, 0, viewW, viewH, BLACK);

    bool strobe = ((int)(elapsed * 30.0f) % 4 == 0);
    Color tint = strobe ? Color{255, 195, 195, 255} : WHITE;
    Rectangle src = {0, 0, (float)tex.width, (float)tex.height};
    Rectangle dst = {
        (viewW - drawW) * 0.5f + shakeX,
        (viewH - drawH) * 0.5f + shakeY,
        drawW,
        drawH
    };
    DrawTexturePro(tex, src, dst, {0, 0}, 0.0f, tint);

    if (elapsed < 0.12f || strobe) {
        unsigned char flashAlpha = (elapsed < 0.12f) ? 110 : 48;
        DrawRectangle(0, 0, viewW, viewH, {190, 15, 25, flashAlpha});
    }
}

void drawEndOverlay(const MazeGameState& state, const CleanFont& uiFont,
                    int viewW, int viewH, float uiScale) {
    if (state.phase == GamePhase::GAME_OVER) {
        DrawRectangle(0, 0, viewW, viewH, {8, 2, 4, 215});

        const char* title = "CAPTURED BY THE STALKER";
        const char* summary = TextFormat("Level %d / %d  |  Keys Recovered: %d / %d",
                                         state.currentLevel, MAX_LEVELS,
                                         state.keysCollected, state.maze.getTotalChests());
        const char* prompt = TextFormat("ENTER / R: Retry Level %d   |   ESC: Main Menu",
                                        state.currentLevel);

        int titleFont = (int)roundf(40.0f * uiScale);
        int subFont = (int)roundf(20.0f * uiScale);
        drawCenteredText(uiFont, title, viewW, viewH / 2 - titleFont - (int)(16 * uiScale),
                         titleFont, {240, 75, 80, 255});
        drawCenteredText(uiFont, summary, viewW, viewH / 2 + (int)(8 * uiScale),
                         subFont, {225, 200, 190, 255});
        drawCenteredText(uiFont, prompt, viewW, viewH / 2 + (int)(44 * uiScale),
                         subFont, {185, 180, 195, 255});
    } else if (state.phase == GamePhase::LEVEL_CLEAR) {
        DrawRectangle(0, 0, viewW, viewH, {4, 10, 12, 205});

        LevelConfig nextCfg = getLevelConfig(state.currentLevel + 1);
        int elapSec = (int)floorf(state.timeElapsed);
        if (elapSec < 0) elapSec = 0;
        float best = state.highScores.levelBestTimes[state.currentLevel - 1];
        const char* bestStr = (best > 0.0f)
            ? TextFormat("%02d:%02d", (int)floorf(best) / 60, (int)floorf(best) % 60)
            : "--:--";

        const char* title = state.newBestTime
            ? TextFormat("LEVEL %d CLEARED!  -  NEW BEST!", state.currentLevel)
            : TextFormat("LEVEL %d CLEARED!", state.currentLevel);
        const char* summary = TextFormat(
            "Time: %02d:%02d   |   Best: %s   |   Next: Level %d (%dx%d, %d chest%s)",
            elapSec / 60, elapSec % 60,
            bestStr,
            nextCfg.level, nextCfg.rows, nextCfg.cols,
            nextCfg.chestCount, nextCfg.chestCount == 1 ? "" : "s"
        );
        const char* prompt = TextFormat("Press ENTER to Descend to Level %d",
                                        state.currentLevel + 1);

        int titleFont = (int)roundf(44.0f * uiScale);
        int subFont = (int)roundf(20.0f * uiScale);
        drawCenteredText(uiFont, title, viewW, viewH / 2 - titleFont - (int)(16 * uiScale),
                         titleFont, {140, 245, 205, 255});
        drawCenteredText(uiFont, summary, viewW, viewH / 2 + (int)(8 * uiScale),
                         subFont, {225, 220, 230, 255});
        drawCenteredText(uiFont, prompt, viewW, viewH / 2 + (int)(44 * uiScale),
                         subFont, {235, 200, 130, 255});
    } else if (state.phase == GamePhase::VICTORY) {
        DrawRectangle(0, 0, viewW, viewH, {5, 8, 12, 215});

        const char* title = "ALL 10 CONFESSIONS COMPLETE - DAWN FOR JULIAN & CLARA";
        float overall = state.highScores.overallBestTime;
        const char* sub = (overall > 0.0f)
            ? TextFormat("Overall Best (All 10 Levels): %02d:%02d   |   ENTER / R: Play Again",
                         (int)floorf(overall) / 60, (int)floorf(overall) % 60)
            : "You faced every truth and freed both souls from purgatory. Press ENTER or R to play again.";
        int titleFont = (int)roundf(38.0f * uiScale);
        int subFont = (int)roundf(20.0f * uiScale);
        drawCenteredText(uiFont, title, viewW, viewH / 2 - titleFont,
                         titleFont, {165, 245, 215, 255});
        drawCenteredText(uiFont, sub, viewW, viewH / 2 + (int)(18 * uiScale),
                         subFont, {225, 220, 230, 255});
    }
}
