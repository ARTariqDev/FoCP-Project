#pragma once

#include "../highscores.hpp"
#include "../levels.hpp"
#include "../maze.hpp"
#include "config.hpp"
#include "../maze_section.hpp"
#include "../../monster/monster.hpp"
#include "../../ui_fonts.hpp"
#include "helpers.hpp"
#include "raylib.h"
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmissing-field-initializers"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#include "raymath.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

#include <string>
#include <vector>

enum class Facing {
    DOWN = 0,
    UP = 1,
    RIGHT = 2,
    LEFT = 3
};

enum class GamePhase {
    PLAYING,
    CHEST_PROMPT,
    JUMPSCARE,
    GAME_OVER,
    LEVEL_CLEAR,
    VICTORY
};

struct Player {
    Vector2 pos = {0.0f, 0.0f};
    float speed = DEFAULT_WALK_SPEED;
    float halfW = PLAYER_HALF_W;
    float halfH = PLAYER_HALF_H;

    Facing facing = Facing::DOWN;
    bool moving = false;
    bool sprinting = false;
    float stamina = MAX_STAMINA;
    float staminaRegenTimer = 0.0f;
    bool exhausted = false;

    int animFrame = 0;
    float animTimer = 0.0f;
    float wallBumpCooldown = 0.0f;
};

const int MONSTER_STAGE_COUNT = 5;

struct MazeTextures {
    Texture2D wall{};
    Texture2D floor{};
    Texture2D chest{};
    Texture2D exit{};
    Texture2D torchSheet{};
    Texture2D bloodStain{};
    Texture2D bones{};
    Texture2D cobweb{};
    Texture2D chains{};
    Texture2D playerSheet{};
    Texture2D playerRunSheet{};
    Texture2D monsterSheets[MONSTER_STAGE_COUNT]{};
    Texture2D lure{};
    Texture2D jumpscare1[MONSTER_STAGE_COUNT]{};
    Texture2D jumpscare2[MONSTER_STAGE_COUNT]{};
    Texture2D lanternOverlay{};
};

struct MazeAudio {
    Sound walkSteps[STEP_SOUND_COUNT]{};
    Sound runSteps[STEP_SOUND_COUNT]{};
    Sound monsterSteps[STEP_SOUND_COUNT]{};
    Sound exhaustedSfx{};
    Sound wallBump{};
    Sound doorLocked{};
    Sound doorUnlock{};
    Sound chestOpen{};
    Sound exitEscape{};
    Sound lureActive{};
    Sound chaseSting{};
    Sound heartbeat{};
    Sound jumpscare{};
    Sound levelClear{};
    Sound timerTick{};
    Music ambience{};
    bool muted = false;
};

struct TorchProp {
    int row = 0;
    int col = 0;
    float phase = 0.0f;
};

enum class FloorDecalKind {
    BLOOD,
    BONES,
    PUDDLE,
    CRACK
};

struct FloorDecal {
    int row = 0;
    int col = 0;
    FloorDecalKind kind = FloorDecalKind::BLOOD;
    float rotation = 0.0f;
    float scale = 0.7f;
    float offsetX = 0.0f;
    float offsetY = 0.0f;
    unsigned char alpha = 210;
    bool flipX = false;
};

struct CobwebProp {
    int row = 0;
    int col = 0;
    int corner = 0; // 0=TL, 1=TR, 2=BR, 3=BL
};

struct MazeDecor {
    std::vector<TorchProp> torches;
    std::vector<GridPos> chains;
    std::vector<FloorDecal> floorDecals;
    std::vector<CobwebProp> cobwebs;
};

struct CollisionResult {
    bool hitWall = false;
    bool hitLockedExit = false;
};

struct ViewBounds {
    int startRow = 0;
    int endRow = 0;
    int startCol = 0;
    int endCol = 0;
};

struct ButtonColors {
    Color normalBg{};
    Color hoverBg{};
    Color pressBg{};
    Color border{};
    Color text = WHITE;
};

struct MazeGameState {
    int currentLevel = 1;
    LevelConfig levelCfg = getLevelConfig(1);
    Maze maze{15, 21};
    MazeDecor decor;
    Player player;
    Monster monster;
    ActiveLure activeLure{};
    Camera2D camera{};

    GamePhase phase = GamePhase::PLAYING;
    int keysCollected = 0;
    GridPos pendingChest{};
    int luresRemaining = 3;
    float timeElapsed = 0.0f;
    HighScoreData highScores{};
    bool newBestTime = false;
    int stepCounter = 0;
    int monsterStepCounter = 0;

    float jumpscareTimer = 0.0f;
    float heartbeatTimer = 0.0f;
    float chestRetryCooldown = 0.0f;
    float chestBumpBannerCooldown = 0.0f;
    float monsterSpeedBoostTimer = 0.0f;
    GridPos failedChest{-1, -1};
    bool monsterHasLos = false;

    bool paused = false;
    int pauseSelected = 0;
    bool returnToMenu = false;
    bool exitGameRequested = false;
    bool externalWindowClosed = false;

    bool lanternEnabled = true;
    float levelFadeTimer = 0.0f;
    bool debugMode = false;
    bool timerPaused = false;
    bool draggingSpeedSlider = false;
    bool snapCamera = true;
    float userZoom = 1.0f;

    std::string bannerText;
    Color bannerColor = BANNER_DEFAULT_COLOR;
    float bannerTimer = 0.0f;

    bool isExitUnlocked() const {
        return keysCollected >= maze.getTotalChests();
    }

    void showBanner(const std::string& msg, Color color, float duration = 4.8f) {
        bannerText = msg;
        bannerColor = color;
        bannerTimer = duration;
    }
};

// =============================================================================
// Shared inline helpers
// =============================================================================

inline float clampf(float val, float low, float high) {
    return Clamp(val, low, high);
}

inline float minScaled(float value, float scale, float minimum) {
    float scaled = value * scale;
    return scaled > minimum ? scaled : minimum;
}

inline Vector2 cellCenter(GridPos cell) {
    return {(cell.col + 0.5f) * TILE_SIZE, (cell.row + 0.5f) * TILE_SIZE};
}

inline void setMazePaused(MazeGameState& state, MazeAudio& audio, bool shouldPause) {
    state.paused = shouldPause;
    state.pauseSelected = 0;
    if (shouldPause) {
        PauseMusicStream(audio.ambience);
        StopSound(audio.lureActive);
    } else {
        ResumeMusicStream(audio.ambience);
    }
}

inline void drawTile(const Texture2D& tex, int row, int col, Color tint = WHITE, float scale = 1.0f) {
    float drawSize = TILE_SIZE * scale;
    float pad = (TILE_SIZE - drawSize) * 0.5f;
    Rectangle src = {0.0f, 0.0f, (float)tex.width, (float)tex.height};
    Rectangle dst = {col * TILE_SIZE + pad, row * TILE_SIZE + pad, drawSize, drawSize};
    DrawTexturePro(tex, src, dst, {0.0f, 0.0f}, 0.0f, tint);
}

inline void drawCenteredText(const CleanFont& font, const char* text, int viewW, int y,
                             int fontSize, Color color) {
    DrawCenteredTextEx(font.font, text, viewW * 0.5f, (float)y, (float)fontSize, color, 1.0f);
}

// =============================================================================
// Raylib 5.x vs 6.x compatibility wrappers
// =============================================================================

inline void drawCircleGradientCompat(Vector2 center, float radius, Color inner, Color outer) {
#if defined(RAYLIB_VERSION_MAJOR) && (RAYLIB_VERSION_MAJOR >= 6)
    DrawCircleGradient(center, radius, inner, outer);
#else
    DrawCircleGradient((int)center.x, (int)center.y, radius, inner, outer);
#endif
}

inline void drawRoundedLinesCompat(Rectangle rec, float roundness, int segments,
                                   float thick, Color color) {
#if defined(RAYLIB_VERSION_MAJOR) && \
    ((RAYLIB_VERSION_MAJOR > 5) || (RAYLIB_VERSION_MAJOR == 5 && RAYLIB_VERSION_MINOR >= 5))
    DrawRectangleRoundedLinesEx(rec, roundness, segments, thick, color);
#else
    DrawRectangleRoundedLines(rec, roundness, segments, thick, color);
#endif
}

inline void setSoundPanCompat(Sound sfx, float panLeftToRight) {
    float pan = clampf(panLeftToRight, -1.0f, 1.0f);
#if defined(RAYLIB_VERSION_MAJOR) && (RAYLIB_VERSION_MAJOR >= 6)
    SetSoundPan(sfx, pan);
#else
    SetSoundPan(sfx, 0.5f - pan * 0.5f);
#endif
}

inline bool drawButton(Rectangle rec, const char* label, int fontSize, float uiScale,
                       Vector2 mousePos, const ButtonColors& colors, const CleanFont& uiFont) {
    bool hover = CheckCollisionPointRec(mousePos, rec);
    bool pressed = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    Color bg = pressed ? colors.pressBg : (hover ? colors.hoverBg : colors.normalBg);
    float thick = uiScale > 1.0f ? uiScale : 1.0f;

    DrawRectangleRounded(rec, 0.2f, 6, bg);
    drawRoundedLinesCompat(rec, 0.2f, 6, thick, colors.border);

    Vector2 textSize = MeasureTextEx(uiFont.font, label, (float)fontSize, 1.0f);
    float textX = rec.x + (rec.width - textSize.x) * 0.5f;
    float textY = rec.y + (rec.height - textSize.y) * 0.5f;
    DrawTextEx(uiFont.font, label, {textX, textY}, (float)fontSize, 1.0f, colors.text);

    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
