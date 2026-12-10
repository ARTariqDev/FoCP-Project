#include "maze.hpp"
#include "levels.hpp"
#include "../monster/monster.hpp"
#include "raylib.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace {

constexpr float TILE_SIZE = 64.0f;
constexpr float DEFAULT_WALK_SPEED = 180.0f;
constexpr float SPRINT_MULTIPLIER = 1.65f;

constexpr float MAX_STAMINA = 100.0f;
constexpr float STAMINA_DRAIN_RATE = 28.0f;
constexpr float STAMINA_REGEN_IDLE = 24.0f;
constexpr float STAMINA_REGEN_WALK = 16.0f;
constexpr float STAMINA_REGEN_DELAY = 0.45f;
constexpr float EXHAUSTION_RECOVERY = 25.0f;

constexpr float LURE_DURATION = 5.0f;
constexpr float JUMPSCARE_DURATION = 1.15f;

constexpr int SHEET_COLS = 8;
constexpr int SHEET_ROWS = 3;

enum class Facing {
    DOWN = 0,
    UP = 1,
    RIGHT = 2,
    LEFT = 3
};

enum class GamePhase {
    PLAYING,
    JUMPSCARE,
    GAME_OVER,
    LEVEL_CLEAR,
    VICTORY
};

struct Player {
    Vector2 pos{0.0f, 0.0f};
    float speed = DEFAULT_WALK_SPEED;
    float halfW = 19.0f;
    float halfH = 19.0f;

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

struct GameTextures {
    Texture2D wall{};
    Texture2D floor{};
    Texture2D chest{};
    Texture2D exit{};
    Texture2D playerSheet{};
    Texture2D playerRunSheet{};
    Texture2D monsterSheet{};
    Texture2D lure{};
    Texture2D jumpscare1{};
    Texture2D jumpscare2{};
    Texture2D lanternOverlay{};
};

struct GameAudio {
    std::array<Sound, 3> walkSteps{};
    std::array<Sound, 3> runSteps{};
    Sound exhaustedSfx{};
    Sound wallBump{};
    Sound doorLocked{};
    Sound doorUnlock{};
    Sound chestOpen{};
    Sound exitEscape{};
    Sound lureActive{};
    Sound chaseSting{};
    Sound monsterStep{};
    Sound heartbeat{};
    Sound jumpscare{};
    Sound levelClear{};
    Sound timerTick{};
    Music ambience{};
    bool muted = false;
};

struct CollisionResult {
    bool hitWall = false;
    bool hitLockedExit = false;
};

constexpr std::array<const char*, 5> LORE_NOTES = {
    "Lore Note I: \"The bells stopped ringing the night The Confessor sealed the choir.\"",
    "Lore Note II: \"Every corridor loops back for those who listen to the rhythm in the dark.\"",
    "Lore Note III: \"He counts our footsteps from the nave. Never stop moving when the beat turns.\"",
    "Lore Note IV: \"Five iron seals bind the outer gate; five truths buried in the dead ends.\"",
    "Lore Note V: \"The last key turns. Step through the perimeter gate and face The Confessor.\""
};

std::string resolveAssetPath(const std::string& relativePath) {
    if (FileExists(relativePath.c_str())) {
        return relativePath;
    }
    std::string parentPath = "../" + relativePath;
    if (FileExists(parentPath.c_str())) {
        return parentPath;
    }
    return relativePath;
}

Texture2D loadSprite(const std::string& path, int filter = TEXTURE_FILTER_POINT) {
    std::string resolved = resolveAssetPath(path);
    Texture2D tex = LoadTexture(resolved.c_str());
    SetTextureFilter(tex, filter);
    return tex;
}

Sound loadSfx(const std::string& path) {
    std::string resolved = resolveAssetPath(path);
    return LoadSound(resolved.c_str());
}

Texture2D createLanternOverlay(int size) {
    Image img = GenImageColor(size, size, BLANK);
    float center = size * 0.5f;
    float maxRadius = center;

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float dx = (x + 0.5f - center) / maxRadius;
            float dy = (y + 0.5f - center) / maxRadius;
            float dist = std::sqrt(dx * dx + dy * dy);

            float t = std::clamp((dist - 0.24f) / 0.72f, 0.0f, 1.0f);
            float smooth = t * t * (3.0f - 2.0f * t);
            unsigned char alpha = static_cast<unsigned char>(smooth * 224.0f);
            ImageDrawPixel(&img, x, y, Color{5, 4, 10, alpha});
        }
    }

    Texture2D tex = LoadTextureFromImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    UnloadImage(img);
    return tex;
}

Vector2 cellCenter(GridPos cell) {
    return {
        (cell.col + 0.5f) * TILE_SIZE,
        (cell.row + 0.5f) * TILE_SIZE
    };
}

CollisionResult moveAndCollide(const Maze& maze, Player& player, Vector2 moveDir, float activeSpeed, bool exitUnlocked, float dt) {
    constexpr float EPS = 0.01f;
    constexpr float CORNER_ASSIST_SPEED = 140.0f;
    constexpr float CORNER_MAX_OVERLAP = 18.0f;

    CollisionResult result{};

    float dx = moveDir.x * activeSpeed * dt;
    if (dx != 0.0f) {
        float nextX = player.pos.x + dx;
        int minRow = static_cast<int>(std::floor((player.pos.y - player.halfH + EPS) / TILE_SIZE));
        int maxRow = static_cast<int>(std::floor((player.pos.y + player.halfH - EPS) / TILE_SIZE));

        if (dx > 0.0f) {
            int col = static_cast<int>(std::floor((nextX + player.halfW) / TILE_SIZE));
            bool blocked = false;
            for (int r = minRow; r <= maxRow; ++r) {
                if (!maze.isWalkable(r, col, exitUnlocked)) {
                    blocked = true;
                    if (maze.at(r, col) == Cell::EXIT && !exitUnlocked) {
                        result.hitLockedExit = true;
                    }
                }
            }
            if (blocked) {
                nextX = col * TILE_SIZE - player.halfW - EPS;
                result.hitWall = true;

                if (moveDir.y == 0.0f && minRow != maxRow) {
                    bool topBlocked = !maze.isWalkable(minRow, col, exitUnlocked);
                    bool botBlocked = !maze.isWalkable(maxRow, col, exitUnlocked);
                    if (topBlocked && !botBlocked) {
                        float overlap = (minRow + 1) * TILE_SIZE - (player.pos.y - player.halfH);
                        if (overlap > 0.0f && overlap <= CORNER_MAX_OVERLAP) {
                            player.pos.y += std::min(overlap, CORNER_ASSIST_SPEED * dt);
                        }
                    } else if (botBlocked && !topBlocked) {
                        float overlap = (player.pos.y + player.halfH) - maxRow * TILE_SIZE;
                        if (overlap > 0.0f && overlap <= CORNER_MAX_OVERLAP) {
                            player.pos.y -= std::min(overlap, CORNER_ASSIST_SPEED * dt);
                        }
                    }
                }
            }
        } else {
            int col = static_cast<int>(std::floor((nextX - player.halfW) / TILE_SIZE));
            bool blocked = false;
            for (int r = minRow; r <= maxRow; ++r) {
                if (!maze.isWalkable(r, col, exitUnlocked)) {
                    blocked = true;
                    if (maze.at(r, col) == Cell::EXIT && !exitUnlocked) {
                        result.hitLockedExit = true;
                    }
                }
            }
            if (blocked) {
                nextX = (col + 1) * TILE_SIZE + player.halfW + EPS;
                result.hitWall = true;

                if (moveDir.y == 0.0f && minRow != maxRow) {
                    bool topBlocked = !maze.isWalkable(minRow, col, exitUnlocked);
                    bool botBlocked = !maze.isWalkable(maxRow, col, exitUnlocked);
                    if (topBlocked && !botBlocked) {
                        float overlap = (minRow + 1) * TILE_SIZE - (player.pos.y - player.halfH);
                        if (overlap > 0.0f && overlap <= CORNER_MAX_OVERLAP) {
                            player.pos.y += std::min(overlap, CORNER_ASSIST_SPEED * dt);
                        }
                    } else if (botBlocked && !topBlocked) {
                        float overlap = (player.pos.y + player.halfH) - maxRow * TILE_SIZE;
                        if (overlap > 0.0f && overlap <= CORNER_MAX_OVERLAP) {
                            player.pos.y -= std::min(overlap, CORNER_ASSIST_SPEED * dt);
                        }
                    }
                }
            }
        }
        player.pos.x = nextX;
    }

    float dy = moveDir.y * activeSpeed * dt;
    if (dy != 0.0f) {
        float nextY = player.pos.y + dy;
        int minCol = static_cast<int>(std::floor((player.pos.x - player.halfW + EPS) / TILE_SIZE));
        int maxCol = static_cast<int>(std::floor((player.pos.x + player.halfW - EPS) / TILE_SIZE));

        if (dy > 0.0f) {
            int row = static_cast<int>(std::floor((nextY + player.halfH) / TILE_SIZE));
            bool blocked = false;
            for (int c = minCol; c <= maxCol; ++c) {
                if (!maze.isWalkable(row, c, exitUnlocked)) {
                    blocked = true;
                    if (maze.at(row, c) == Cell::EXIT && !exitUnlocked) {
                        result.hitLockedExit = true;
                    }
                }
            }
            if (blocked) {
                nextY = row * TILE_SIZE - player.halfH - EPS;
                result.hitWall = true;

                if (moveDir.x == 0.0f && minCol != maxCol) {
                    bool leftBlocked = !maze.isWalkable(row, minCol, exitUnlocked);
                    bool rightBlocked = !maze.isWalkable(row, maxCol, exitUnlocked);
                    if (leftBlocked && !rightBlocked) {
                        float overlap = (minCol + 1) * TILE_SIZE - (player.pos.x - player.halfW);
                        if (overlap > 0.0f && overlap <= CORNER_MAX_OVERLAP) {
                            player.pos.x += std::min(overlap, CORNER_ASSIST_SPEED * dt);
                        }
                    } else if (rightBlocked && !leftBlocked) {
                        float overlap = (player.pos.x + player.halfW) - maxCol * TILE_SIZE;
                        if (overlap > 0.0f && overlap <= CORNER_MAX_OVERLAP) {
                            player.pos.x -= std::min(overlap, CORNER_ASSIST_SPEED * dt);
                        }
                    }
                }
            }
        } else {
            int row = static_cast<int>(std::floor((nextY - player.halfH) / TILE_SIZE));
            bool blocked = false;
            for (int c = minCol; c <= maxCol; ++c) {
                if (!maze.isWalkable(row, c, exitUnlocked)) {
                    blocked = true;
                    if (maze.at(row, c) == Cell::EXIT && !exitUnlocked) {
                        result.hitLockedExit = true;
                    }
                }
            }
            if (blocked) {
                nextY = (row + 1) * TILE_SIZE + player.halfH + EPS;
                result.hitWall = true;

                if (moveDir.x == 0.0f && minCol != maxCol) {
                    bool leftBlocked = !maze.isWalkable(row, minCol, exitUnlocked);
                    bool rightBlocked = !maze.isWalkable(row, maxCol, exitUnlocked);
                    if (leftBlocked && !rightBlocked) {
                        float overlap = (minCol + 1) * TILE_SIZE - (player.pos.x - player.halfW);
                        if (overlap > 0.0f && overlap <= CORNER_MAX_OVERLAP) {
                            player.pos.x += std::min(overlap, CORNER_ASSIST_SPEED * dt);
                        }
                    } else if (rightBlocked && !leftBlocked) {
                        float overlap = (player.pos.x + player.halfW) - maxCol * TILE_SIZE;
                        if (overlap > 0.0f && overlap <= CORNER_MAX_OVERLAP) {
                            player.pos.x -= std::min(overlap, CORNER_ASSIST_SPEED * dt);
                        }
                    }
                }
            }
        }
        player.pos.y = nextY;
    }

    return result;
}

void drawTile(const Texture2D& tex, int row, int col, Color tint = WHITE, float scale = 1.0f) {
    float drawSize = TILE_SIZE * scale;
    float pad = (TILE_SIZE - drawSize) * 0.5f;
    Rectangle src{0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)};
    Rectangle dst{
        col * TILE_SIZE + pad,
        row * TILE_SIZE + pad,
        drawSize,
        drawSize
    };
    DrawTexturePro(tex, src, dst, {0.0f, 0.0f}, 0.0f, tint);
}

void drawCircleGradientCompat(Vector2 center, float radius, Color inner, Color outer) {
#if defined(RAYLIB_VERSION_MAJOR) && (RAYLIB_VERSION_MAJOR >= 6)
    DrawCircleGradient(center, radius, inner, outer);
#else
    DrawCircleGradient(static_cast<int>(center.x), static_cast<int>(center.y), radius, inner, outer);
#endif
}

void drawRoundedLinesCompat(Rectangle rec, float roundness, int segments, float thick, Color color) {
#if defined(RAYLIB_VERSION_MAJOR) && ((RAYLIB_VERSION_MAJOR > 5) || (RAYLIB_VERSION_MAJOR == 5 && RAYLIB_VERSION_MINOR >= 5))
    DrawRectangleRoundedLinesEx(rec, roundness, segments, thick, color);
#else
    DrawRectangleRoundedLines(rec, roundness, segments, thick, color);
#endif
}

void playFootstep(GameAudio& audio, int& stepCounter, bool sprinting) {
    auto& bank = sprinting ? audio.runSteps : audio.walkSteps;
    int idx = stepCounter % static_cast<int>(bank.size());
    ++stepCounter;
    float pitch = 0.93f + static_cast<float>(GetRandomValue(0, 14)) * 0.01f;
    SetSoundVolume(bank[idx], sprinting ? 0.64f : 0.48f);
    SetSoundPitch(bank[idx], pitch);
    PlaySound(bank[idx]);
}

bool drawButton(Rectangle rec, const char* label, int fontSize, float uiScale, Vector2 mousePos,
                Color normalBg, Color hoverBg, Color pressBg, Color borderCol, Color textCol = WHITE) {
    bool hover = CheckCollisionPointRec(mousePos, rec);
    bool pressed = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    Color bg = pressed ? pressBg : (hover ? hoverBg : normalBg);
    DrawRectangleRounded(rec, 0.2f, 6, bg);
    drawRoundedLinesCompat(rec, 0.2f, 6, std::max(1.0f, uiScale), borderCol);
    int tw = MeasureText(label, fontSize);
    DrawText(
        label,
        static_cast<int>(rec.x + (rec.width - tw) * 0.5f),
        static_cast<int>(rec.y + (rec.height - fontSize) * 0.5f),
        fontSize,
        textCol
    );
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Rythm Hell");
    SetWindowMinSize(640, 480);
    MaximizeWindow();
    SetTargetFPS(60);

    // Initialize raylib audio engine and load all SFX + ambience.
    InitAudioDevice();
    GameAudio audio;
    audio.walkSteps[0] = loadSfx("assets/sfx/walk_1.wav");
    audio.walkSteps[1] = loadSfx("assets/sfx/walk_2.wav");
    audio.walkSteps[2] = loadSfx("assets/sfx/walk_3.wav");
    for (auto& s : audio.walkSteps) SetSoundVolume(s, 0.48f);

    audio.runSteps[0] = loadSfx("assets/sfx/run_1.wav");
    audio.runSteps[1] = loadSfx("assets/sfx/run_2.wav");
    audio.runSteps[2] = loadSfx("assets/sfx/run_3.wav");
    for (auto& s : audio.runSteps) SetSoundVolume(s, 0.64f);

    audio.exhaustedSfx = loadSfx("assets/sfx/exhausted.wav");
    SetSoundVolume(audio.exhaustedSfx, 0.55f);

    audio.wallBump = loadSfx("assets/sfx/wall_bump.wav");
    SetSoundVolume(audio.wallBump, 0.45f);

    audio.doorLocked = loadSfx("assets/sfx/door_locked.wav");
    SetSoundVolume(audio.doorLocked, 0.72f);

    audio.doorUnlock = loadSfx("assets/sfx/door_unlock.wav");
    SetSoundVolume(audio.doorUnlock, 0.85f);

    audio.chestOpen = loadSfx("assets/sfx/chest_open.wav");
    SetSoundVolume(audio.chestOpen, 0.75f);

    audio.exitEscape = loadSfx("assets/sfx/exit_escape.wav");
    SetSoundVolume(audio.exitEscape, 0.85f);

    audio.lureActive = loadSfx("assets/sfx/lure_active.wav");
    SetSoundVolume(audio.lureActive, 0.72f);

    audio.chaseSting = loadSfx("assets/sfx/chase_sting.wav");
    SetSoundVolume(audio.chaseSting, 0.78f);

    audio.monsterStep = loadSfx("assets/sfx/monster_step.wav");
    SetSoundVolume(audio.monsterStep, 0.70f);

    audio.heartbeat = loadSfx("assets/sfx/heartbeat.wav");
    SetSoundVolume(audio.heartbeat, 0.65f);

    audio.jumpscare = loadSfx("assets/sfx/jumpscare.wav");
    SetSoundVolume(audio.jumpscare, 0.92f);

    audio.levelClear = loadSfx("assets/sfx/level_clear.wav");
    SetSoundVolume(audio.levelClear, 0.80f);

    audio.timerTick = loadSfx("assets/sfx/timer_tick.wav");
    SetSoundVolume(audio.timerTick, 0.55f);

    audio.ambience = LoadMusicStream(resolveAssetPath("assets/sfx/ambience.wav").c_str());
    audio.ambience.looping = true;
    SetMusicVolume(audio.ambience, 0.34f);
    PlayMusicStream(audio.ambience);

    // Load sprites AFTER InitWindow.
    GameTextures textures;
    textures.wall = loadSprite("maze/assets/wall.png");
    textures.floor = loadSprite("maze/assets/floor.png");
    textures.chest = loadSprite("maze/assets/chest.png");
    textures.exit = loadSprite("maze/assets/exit.png");
    textures.playerSheet = loadSprite("assets/player_sheet.png");
    textures.playerRunSheet = loadSprite("assets/player_run_sheet.png");
    textures.monsterSheet = loadSprite("monster/assets/monster_sheet.png");
    textures.lure = loadSprite("assets/lure.png");
    textures.jumpscare1 = loadSprite("monster/assets/jumpscare_1.png", TEXTURE_FILTER_BILINEAR);
    textures.jumpscare2 = loadSprite("monster/assets/jumpscare_2.png", TEXTURE_FILTER_BILINEAR);
    textures.lanternOverlay = createLanternOverlay(512);

    int currentLevel = 1;
    LevelConfig levelCfg = getLevelConfig(currentLevel);
    Maze maze(levelCfg.rows, levelCfg.cols);
    Player player;
    Monster monster;
    ActiveLure activeLure{};
    Camera2D camera{};

    GamePhase phase = GamePhase::PLAYING;
    int keysCollected = 0;
    int luresRemaining = levelCfg.lureCount;
    float timeRemaining = levelCfg.timeLimitSec;
    int lastWholeSecond = static_cast<int>(std::ceil(timeRemaining));
    int stepCounter = 0;

    bool timeExpired = false;
    float jumpscareTimer = 0.0f;
    float heartbeatTimer = 0.0f;
    bool monsterHasLos = false;

    bool lanternEnabled = true;
    bool debugMode = false;
    bool timerPaused = false;
    bool draggingSpeedSlider = false;
    bool snapCamera = true;
    float userZoom = 1.0f;

    std::string bannerText;
    Color bannerColor{230, 195, 130, 255};
    float bannerTimer = 0.0f;

    auto showBanner = [&](const std::string& msg, Color color, float duration = 4.8f) {
        bannerText = msg;
        bannerColor = color;
        bannerTimer = duration;
    };

    auto triggerJumpscare = [&](bool fromTimeout) {
        if (phase == GamePhase::JUMPSCARE || phase == GamePhase::GAME_OVER) return;
        phase = GamePhase::JUMPSCARE;
        timeExpired = fromTimeout;
        jumpscareTimer = JUMPSCARE_DURATION;
        activeLure.active = false;
        activeLure.timer = 0.0f;
        StopSound(audio.lureActive);
        PlaySound(audio.jumpscare);
    };

    auto loadLevel = [&](int lvl) {
        currentLevel = std::clamp(lvl, 1, MAX_LEVELS);
        levelCfg = getLevelConfig(currentLevel);
        maze = Maze(levelCfg.rows, levelCfg.cols);
        maze.generate(levelCfg.chestCount);

        player.pos = cellCenter(maze.getStart());
        player.facing = Facing::DOWN;
        player.moving = false;
        player.sprinting = false;
        player.stamina = MAX_STAMINA;
        player.staminaRegenTimer = 0.0f;
        player.exhausted = false;
        player.animFrame = 0;
        player.animTimer = 0.0f;
        player.wallBumpCooldown = 0.0f;

        monster.reset(maze, TILE_SIZE);
        monsterHasLos = false;

        activeLure = ActiveLure{};
        StopSound(audio.lureActive);

        keysCollected = 0;
        luresRemaining = levelCfg.lureCount;
        timeRemaining = levelCfg.timeLimitSec;
        lastWholeSecond = static_cast<int>(std::ceil(timeRemaining));
        timeExpired = false;
        jumpscareTimer = 0.0f;
        heartbeatTimer = 0.0f;
        phase = GamePhase::PLAYING;
        snapCamera = true;

        camera.target = player.pos;
        camera.rotation = 0.0f;

        if (levelCfg.chestCount == 0) {
            showBanner(
                TextFormat("LEVEL %d - Find the outer perimeter exit! Press SPACE to drop a lure.", currentLevel),
                Color{170, 235, 210, 255},
                5.0f
            );
        } else {
            showBanner(
                TextFormat("LEVEL %d - Recover %d lore chest%s to unseal the perimeter exit!",
                           currentLevel, levelCfg.chestCount, levelCfg.chestCount == 1 ? "" : "s"),
                Color{235, 200, 135, 255},
                5.0f
            );
        }
    };

    loadLevel(1);

    while (!WindowShouldClose()) {
        float dt = std::min(GetFrameTime(), 0.05f);
        UpdateMusicStream(audio.ambience);

        int viewW = GetRenderWidth();
        int viewH = GetRenderHeight();
        float uiScale = std::max(1.0f, static_cast<float>(viewH) / 900.0f);

        Vector2 mousePos = GetMousePosition();
        if (GetScreenWidth() > 0 && GetScreenHeight() > 0) {
            mousePos.x *= static_cast<float>(viewW) / static_cast<float>(GetScreenWidth());
            mousePos.y *= static_cast<float>(viewH) / static_cast<float>(GetScreenHeight());
        }

        // Global toggles & controls.
        bool ctrlDown = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        bool shiftDown = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);

        if (ctrlDown && IsKeyPressed(KEY_D)) {
            debugMode = !debugMode;
            draggingSpeedSlider = false;
            snapCamera = true;
        }
        if (IsKeyPressed(KEY_L)) {
            lanternEnabled = !lanternEnabled;
        }
        if (IsKeyPressed(KEY_M)) {
            audio.muted = !audio.muted;
            SetMasterVolume(audio.muted ? 0.0f : 1.0f);
        }
        if (IsKeyPressed(KEY_F11)) {
            ToggleBorderlessWindowed();
        }

        // Restart / level advance hotkeys depending on current phase.
        if (phase == GamePhase::PLAYING) {
            if (IsKeyPressed(KEY_R)) {
                loadLevel(shiftDown ? 1 : currentLevel);
            }
        } else if (phase == GamePhase::GAME_OVER) {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_R)) {
                loadLevel(shiftDown ? 1 : currentLevel);
            }
        } else if (phase == GamePhase::LEVEL_CLEAR) {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                loadLevel(currentLevel + 1);
            } else if (IsKeyPressed(KEY_R)) {
                loadLevel(currentLevel);
            }
        } else if (phase == GamePhase::VICTORY) {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_R)) {
                loadLevel(1);
            }
        }

        float wheel = GetMouseWheelMove();
        if (!debugMode && phase == GamePhase::PLAYING && wheel != 0.0f) {
            userZoom = std::clamp(userZoom + wheel * 0.12f, 0.55f, 2.2f);
        }

        if (player.wallBumpCooldown > 0.0f) {
            player.wallBumpCooldown = std::max(0.0f, player.wallBumpCooldown - dt);
        }
        if (bannerTimer > 0.0f) {
            bannerTimer = std::max(0.0f, bannerTimer - dt);
        }

        bool exitUnlocked = (keysCollected >= maze.getTotalChests());

        // --- Gameplay Update ---
        if (phase == GamePhase::PLAYING) {
            // Hard Countdown Timer.
            if (!timerPaused) {
                timeRemaining = std::max(0.0f, timeRemaining - dt);
                int wholeSec = static_cast<int>(std::ceil(timeRemaining));
                if (wholeSec < lastWholeSecond) {
                    lastWholeSecond = wholeSec;
                    if (wholeSec > 0 && wholeSec <= 15) {
                        PlaySound(audio.timerTick);
                    }
                }
                if (timeRemaining <= 0.0f) {
                    triggerJumpscare(true);
                }
            }
        }

        if (phase == GamePhase::PLAYING) {
            // Spacebar Lure System (5.0s sound decoy on player's exact current tile).
            if (IsKeyPressed(KEY_SPACE)) {
                if (activeLure.active) {
                    showBanner("Lure already active — wait for the sound to fade!", Color{235, 195, 130, 255}, 1.8f);
                } else if (luresRemaining <= 0) {
                    showBanner("No lures remaining on this level!", Color{235, 115, 115, 255}, 2.0f);
                } else {
                    int pRow = static_cast<int>(std::floor(player.pos.y / TILE_SIZE));
                    int pCol = static_cast<int>(std::floor(player.pos.x / TILE_SIZE));
                    if (maze.isWalkable(pRow, pCol, false)) {
                        --luresRemaining;
                        activeLure.active = true;
                        activeLure.cell = {pRow, pCol};
                        activeLure.pos = cellCenter(activeLure.cell);
                        activeLure.duration = LURE_DURATION;
                        activeLure.timer = LURE_DURATION;
                        StopSound(audio.lureActive);
                        PlaySound(audio.lureActive);
                        showBanner("LURE ACTIVATED (5.0s) - Move away before it stops!", Color{140, 225, 245, 255}, 2.6f);
                    }
                }
            }

            if (activeLure.active) {
                activeLure.timer -= dt;
                if (activeLure.timer <= 0.0f) {
                    activeLure.active = false;
                    activeLure.timer = 0.0f;
                    StopSound(audio.lureActive);
                }
            }

            // Player Arrow-Key Movement, Stamina, Animation & Wall Collision.
            Vector2 moveDir{0.0f, 0.0f};
            if (IsKeyDown(KEY_RIGHT)) moveDir.x += 1.0f;
            if (IsKeyDown(KEY_LEFT))  moveDir.x -= 1.0f;
            if (IsKeyDown(KEY_DOWN))  moveDir.y += 1.0f;
            if (IsKeyDown(KEY_UP))    moveDir.y -= 1.0f;

            float len = std::sqrt(moveDir.x * moveDir.x + moveDir.y * moveDir.y);
            bool wantsToMove = (len > 0.0f);
            bool canSprint = !player.exhausted && player.stamina > 0.0f;
            player.sprinting = wantsToMove && shiftDown && canSprint;

            if (wantsToMove) {
                if (std::abs(moveDir.x) >= std::abs(moveDir.y)) {
                    player.facing = (moveDir.x > 0.0f) ? Facing::RIGHT : Facing::LEFT;
                } else {
                    player.facing = (moveDir.y > 0.0f) ? Facing::DOWN : Facing::UP;
                }

                moveDir.x /= len;
                moveDir.y /= len;

                float activeSpeed = player.sprinting ? (player.speed * SPRINT_MULTIPLIER) : player.speed;
                Vector2 prevPos = player.pos;
                CollisionResult colRes = moveAndCollide(maze, player, moveDir, activeSpeed, exitUnlocked, dt);

                float movedDist = std::hypot(player.pos.x - prevPos.x, player.pos.y - prevPos.y);
                player.moving = (movedDist > 0.05f);
                if (!player.moving) {
                    player.sprinting = false;
                }

                if (colRes.hitLockedExit && player.wallBumpCooldown <= 0.0f) {
                    PlaySound(audio.doorLocked);
                    showBanner(
                        TextFormat("EXIT SEALED - Recover all lore keys (%d / %d) first!",
                                   keysCollected, maze.getTotalChests()),
                        Color{245, 115, 115, 255},
                        3.2f
                    );
                    player.wallBumpCooldown = 0.55f;
                } else if (colRes.hitWall && !player.moving && player.wallBumpCooldown <= 0.0f) {
                    SetSoundPitch(audio.wallBump, 0.90f + static_cast<float>(GetRandomValue(0, 20)) * 0.01f);
                    PlaySound(audio.wallBump);
                    player.wallBumpCooldown = 0.42f;
                }
            } else {
                player.moving = false;
                player.sprinting = false;
            }

            // Stamina update.
            if (player.sprinting) {
                player.stamina = std::max(0.0f, player.stamina - STAMINA_DRAIN_RATE * dt);
                player.staminaRegenTimer = STAMINA_REGEN_DELAY;
                if (player.stamina <= 0.0f) {
                    player.exhausted = true;
                    player.sprinting = false;
                    PlaySound(audio.exhaustedSfx);
                }
            } else {
                if (player.staminaRegenTimer > 0.0f) {
                    player.staminaRegenTimer = std::max(0.0f, player.staminaRegenTimer - dt);
                } else if (player.stamina < MAX_STAMINA) {
                    float regenRate = player.moving ? STAMINA_REGEN_WALK : STAMINA_REGEN_IDLE;
                    player.stamina = std::min(MAX_STAMINA, player.stamina + regenRate * dt);
                }
                if (player.exhausted && player.stamina >= EXHAUSTION_RECOVERY) {
                    player.exhausted = false;
                }
            }

            // 8-frame player walk/run animation + distinct audio.
            if (player.moving) {
                float frameDuration = player.sprinting ? 0.048f : 0.072f;
                player.animTimer += dt;
                if (player.animTimer >= frameDuration) {
                    player.animTimer -= frameDuration;
                    player.animFrame = (player.animFrame + 1) % SHEET_COLS;
                    bool isContactFrame = player.sprinting
                        ? (player.animFrame == 0 || player.animFrame == 4)
                        : (player.animFrame == 2 || player.animFrame == 6);
                    if (isContactFrame) {
                        playFootstep(audio, stepCounter, player.sprinting);
                    }
                }
            } else {
                player.animFrame = 0;
                player.animTimer = 0.0f;
            }

            // Chest pickup & unlocked perimeter Exit check.
            int minCol = static_cast<int>(std::floor((player.pos.x - player.halfW * 0.7f) / TILE_SIZE));
            int maxCol = static_cast<int>(std::floor((player.pos.x + player.halfW * 0.7f) / TILE_SIZE));
            int minRow = static_cast<int>(std::floor((player.pos.y - player.halfH * 0.7f) / TILE_SIZE));
            int maxRow = static_cast<int>(std::floor((player.pos.y + player.halfH * 0.7f) / TILE_SIZE));

            for (int r = minRow; r <= maxRow && phase == GamePhase::PLAYING; ++r) {
                for (int c = minCol; c <= maxCol && phase == GamePhase::PLAYING; ++c) {
                    Cell cell = maze.at(r, c);
                    if (cell == Cell::CHEST) {
                        maze.set(r, c, Cell::FLOOR);
                        int noteIdx = std::min(keysCollected, static_cast<int>(LORE_NOTES.size()) - 1);
                        ++keysCollected;
                        PlaySound(audio.chestOpen);

                        if (keysCollected >= maze.getTotalChests()) {
                            exitUnlocked = true;
                            PlaySound(audio.doorUnlock);
                            showBanner(
                                std::string(LORE_NOTES[noteIdx]) + "  [PERIMETER EXIT UNSEALED]",
                                Color{140, 250, 210, 255},
                                6.0f
                            );
                        } else {
                            showBanner(LORE_NOTES[noteIdx], Color{235, 200, 135, 255}, 5.0f);
                        }
                    } else if (cell == Cell::EXIT && exitUnlocked) {
                        StopSound(audio.lureActive);
                        activeLure.active = false;
                        player.moving = false;
                        player.sprinting = false;
                        player.animFrame = 0;
                        if (currentLevel >= MAX_LEVELS) {
                            phase = GamePhase::VICTORY;
                            PlaySound(audio.exitEscape);
                        } else {
                            phase = GamePhase::LEVEL_CLEAR;
                            PlaySound(audio.levelClear);
                        }
                    }
                }
            }

            // Monster AI Priority State Machine Update.
            if (phase == GamePhase::PLAYING) {
                MonsterUpdateEvents mEvents = monster.update(maze, levelCfg, player.pos, TILE_SIZE, activeLure, dt);
                monsterHasLos = mEvents.hasLos;

                if (mEvents.capturedPlayer) {
                    triggerJumpscare(false);
                } else {
                    if (mEvents.enteredChase) {
                        PlaySound(audio.chaseSting);
                    }
                    float distTiles = std::hypot(monster.getPos().x - player.pos.x, monster.getPos().y - player.pos.y) / TILE_SIZE;
                    if (mEvents.stepped && distTiles < 12.0f) {
                        float falloff = std::pow(std::clamp(1.0f - distTiles / 12.0f, 0.0f, 1.0f), 1.45f);
                        SetSoundVolume(audio.monsterStep, 0.78f * falloff);
                        SetSoundPitch(audio.monsterStep, 0.90f + static_cast<float>(GetRandomValue(0, 18)) * 0.01f);
                        PlaySound(audio.monsterStep);
                    }

                    // Proximity heartbeat when monster is close or chasing.
                    bool danger = (distTiles < 7.5f || monster.getState() == MonsterState::CHASE);
                    if (danger) {
                        heartbeatTimer -= dt;
                        if (heartbeatTimer <= 0.0f) {
                            float proximity = std::clamp(1.0f - distTiles / 8.0f, 0.15f, 1.0f);
                            SetSoundVolume(audio.heartbeat, 0.25f + 0.55f * proximity);
                            PlaySound(audio.heartbeat);
                            heartbeatTimer = 1.05f - 0.62f * proximity;
                        }
                    } else {
                        heartbeatTimer = 0.0f;
                    }
                }
            }
        } else if (phase == GamePhase::JUMPSCARE) {
            jumpscareTimer -= dt;
            if (jumpscareTimer <= 0.0f) {
                phase = GamePhase::GAME_OVER;
            }
        }

        // --- Debug Panel Geometry & Input ---
        float panelW = 325.0f * uiScale;
        float panelPad = 18.0f * uiScale;
        Rectangle debugPanel{
            static_cast<float>(viewW) - panelW - panelPad,
            panelPad,
            panelW,
            static_cast<float>(viewH) - panelPad * 2.0f
        };

        float sliderMin = 60.0f;
        float sliderMax = 700.0f;
        float innerX = debugPanel.x + 18.0f * uiScale;
        float innerW = debugPanel.width - 36.0f * uiScale;

        float btnGap = 10.0f * uiScale;
        float halfBtnW = (innerW - btnGap) * 0.5f;

        Rectangle prevLvlBtn{innerX, debugPanel.y + 84.0f * uiScale, halfBtnW, 34.0f * uiScale};
        Rectangle nextLvlBtn{innerX + halfBtnW + btnGap, debugPanel.y + 84.0f * uiScale, halfBtnW, 34.0f * uiScale};

        Rectangle speedTrack{innerX, prevLvlBtn.y + prevLvlBtn.height + 42.0f * uiScale, innerW, 10.0f * uiScale};
        Rectangle speedHitbox{
            speedTrack.x - 10.0f * uiScale,
            speedTrack.y - 14.0f * uiScale,
            speedTrack.width + 20.0f * uiScale,
            speedTrack.height + 28.0f * uiScale
        };
        Rectangle resetSpeedBtn{innerX, speedTrack.y + 22.0f * uiScale, innerW, 32.0f * uiScale};
        Rectangle regenBtn{innerX, resetSpeedBtn.y + resetSpeedBtn.height + 12.0f * uiScale, innerW, 36.0f * uiScale};
        Rectangle alertBtn{innerX, regenBtn.y + regenBtn.height + 10.0f * uiScale, innerW, 36.0f * uiScale};
        Rectangle timerBtn{innerX, alertBtn.y + alertBtn.height + 10.0f * uiScale, innerW, 34.0f * uiScale};

        if (debugMode) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mousePos, speedHitbox)) {
                draggingSpeedSlider = true;
            }
            if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                draggingSpeedSlider = false;
            }
            if (draggingSpeedSlider) {
                float t = std::clamp((mousePos.x - speedTrack.x) / speedTrack.width, 0.0f, 1.0f);
                player.speed = sliderMin + t * (sliderMax - sliderMin);
            }
        } else {
            draggingSpeedSlider = false;
        }

        // --- Camera Setup ---
        float mazeWorldW = maze.getCols() * TILE_SIZE;
        float mazeWorldH = maze.getRows() * TILE_SIZE;

        if (debugMode) {
            float availW = std::max(100.0f, debugPanel.x - panelPad * 2.0f);
            float availH = std::max(100.0f, static_cast<float>(viewH) - panelPad * 2.0f);
            camera.zoom = std::min(availW / mazeWorldW, availH / mazeWorldH);
            camera.offset = {panelPad + availW * 0.5f, static_cast<float>(viewH) * 0.5f};
            camera.target = {mazeWorldW * 0.5f, mazeWorldH * 0.5f};
            snapCamera = false;
        } else {
            camera.offset = {viewW * 0.5f, viewH * 0.5f};
            float baseZoom = static_cast<float>(viewH) / (TILE_SIZE * 9.5f);
            camera.zoom = std::max(0.35f, baseZoom * userZoom);

            float halfViewW = (viewW * 0.5f) / camera.zoom;
            float halfViewH = (viewH * 0.5f) / camera.zoom;

            Vector2 desiredTarget = player.pos;
            if (mazeWorldW > halfViewW * 2.0f) {
                desiredTarget.x = std::clamp(desiredTarget.x, halfViewW, mazeWorldW - halfViewW);
            } else {
                desiredTarget.x = mazeWorldW * 0.5f;
            }
            if (mazeWorldH > halfViewH * 2.0f) {
                desiredTarget.y = std::clamp(desiredTarget.y, halfViewH, mazeWorldH - halfViewH);
            } else {
                desiredTarget.y = mazeWorldH * 0.5f;
            }

            if (snapCamera) {
                camera.target = desiredTarget;
                snapCamera = false;
            } else {
                float followAlpha = 1.0f - std::exp(-9.0f * dt);
                camera.target.x += (desiredTarget.x - camera.target.x) * followAlpha;
                camera.target.y += (desiredTarget.y - camera.target.y) * followAlpha;
            }
        }

        Vector2 topLeftWorld = GetScreenToWorld2D({0.0f, 0.0f}, camera);
        Vector2 bottomRightWorld = GetScreenToWorld2D(
            {static_cast<float>(viewW), static_cast<float>(viewH)}, camera
        );

        int startCol = std::max(0, static_cast<int>(std::floor(topLeftWorld.x / TILE_SIZE)) - 1);
        int endCol   = std::min(maze.getCols() - 1, static_cast<int>(std::ceil(bottomRightWorld.x / TILE_SIZE)) + 1);
        int startRow = std::max(0, static_cast<int>(std::floor(topLeftWorld.y / TILE_SIZE)) - 1);
        int endRow   = std::min(maze.getRows() - 1, static_cast<int>(std::ceil(bottomRightWorld.y / TILE_SIZE)) + 1);

        float timeSec = static_cast<float>(GetTime());
        float pulse = 0.85f + 0.15f * std::sin(timeSec * 3.5f);
        float lanternFlicker = 1.0f + 0.06f * std::sin(timeSec * 11.3f) + 0.04f * std::cos(timeSec * 17.7f);

        // --- Render ---
        BeginDrawing();
        ClearBackground(Color{8, 7, 12, 255});

        BeginMode2D(camera);

        // 1. Maze tiles.
        for (int r = startRow; r <= endRow; ++r) {
            for (int c = startCol; c <= endCol; ++c) {
                Cell cell = maze.at(r, c);
                switch (cell) {
                    case Cell::WALL:
                        drawTile(textures.wall, r, c);
                        break;
                    case Cell::FLOOR:
                        drawTile(textures.floor, r, c);
                        break;
                    case Cell::CHEST:
                        drawTile(textures.floor, r, c);
                        drawTile(textures.chest, r, c, WHITE, 0.80f);
                        break;
                    case Cell::EXIT: {
                        if (exitUnlocked) {
                            unsigned char glow = static_cast<unsigned char>(215 + 40 * pulse);
                            drawTile(textures.exit, r, c, Color{glow, 255, glow, 255});
                        } else {
                            drawTile(textures.exit, r, c, Color{125, 72, 78, 255});
                            float x0 = c * TILE_SIZE;
                            float y0 = r * TILE_SIZE;
                            DrawLineEx({x0 + 6, y0 + 6}, {x0 + TILE_SIZE - 6, y0 + TILE_SIZE - 6}, 4.0f, Color{45, 22, 26, 235});
                            DrawLineEx({x0 + TILE_SIZE - 6, y0 + 6}, {x0 + 6, y0 + TILE_SIZE - 6}, 4.0f, Color{45, 22, 26, 235});
                            DrawRectangle(static_cast<int>(x0 + TILE_SIZE * 0.5f - 8), static_cast<int>(y0 + TILE_SIZE * 0.5f - 6), 16, 14, Color{175, 45, 55, 255});
                            DrawCircleLines(static_cast<int>(x0 + TILE_SIZE * 0.5f), static_cast<int>(y0 + TILE_SIZE * 0.5f - 8), 6.0f, Color{210, 120, 125, 255});
                        }
                        break;
                    }
                }
            }
        }

        // 2. Active Spacebar Lure with pulsing sound wave rings.
        if (activeLure.active) {
            for (int wave = 0; wave < 3; ++wave) {
                float phaseW = std::fmod(timeSec * 1.4f + wave * 0.333f, 1.0f);
                float radius = TILE_SIZE * (0.35f + phaseW * 2.4f);
                unsigned char alpha = static_cast<unsigned char>((1.0f - phaseW) * 195.0f);
                DrawCircleLines(
                    static_cast<int>(activeLure.pos.x),
                    static_cast<int>(activeLure.pos.y),
                    radius,
                    Color{130, 225, 240, alpha}
                );
            }
            drawCircleGradientCompat(activeLure.pos, TILE_SIZE * 0.85f, Color{150, 230, 240, 55}, BLANK);
            drawTile(textures.lure, activeLure.cell.row, activeLure.cell.col, WHITE, 0.72f);

            const char* lureSec = TextFormat("%.1fs", std::max(0.0f, activeLure.timer));
            int lw = MeasureText(lureSec, 14);
            DrawText(
                lureSec,
                static_cast<int>(activeLure.pos.x - lw * 0.5f),
                static_cast<int>(activeLure.pos.y - TILE_SIZE * 0.52f),
                14,
                Color{170, 245, 255, 255}
            );
        }

        // 3. Animated Player Sprite.
        {
            const Texture2D& activeSheet = (player.sprinting && player.moving)
                ? textures.playerRunSheet
                : textures.playerSheet;
            float cellW = static_cast<float>(activeSheet.width) / SHEET_COLS;
            float cellH = static_cast<float>(activeSheet.height) / SHEET_ROWS;

            int sheetRow = 0;
            bool flipX = false;
            switch (player.facing) {
                case Facing::DOWN:  sheetRow = 0; flipX = false; break;
                case Facing::UP:    sheetRow = 1; flipX = false; break;
                case Facing::RIGHT: sheetRow = 2; flipX = false; break;
                case Facing::LEFT:  sheetRow = 2; flipX = true;  break;
            }

            Rectangle src{
                player.animFrame * cellW,
                sheetRow * cellH,
                flipX ? -cellW : cellW,
                cellH
            };

            float spriteSize = TILE_SIZE * 0.84f;
            Rectangle dst{
                player.pos.x - spriteSize * 0.5f,
                player.pos.y + player.halfH - spriteSize + 2.0f,
                spriteSize,
                spriteSize
            };

            drawCircleGradientCompat(
                player.pos,
                TILE_SIZE * 1.55f * lanternFlicker,
                Color{255, 190, 95, 42},
                BLANK
            );

            DrawEllipse(
                static_cast<int>(player.pos.x),
                static_cast<int>(player.pos.y + player.halfH - 2.0f),
                player.sprinting ? 16.0f : 14.0f,
                5.0f,
                Color{0, 0, 0, 120}
            );

            DrawTexturePro(activeSheet, src, dst, {0.0f, 0.0f}, 0.0f, WHITE);
        }

        // 4. Animated Stalker Monster Sprite.
        {
            Vector2 mPos = monster.getPos();
            float cellW = static_cast<float>(textures.monsterSheet.width) / SHEET_COLS;
            float cellH = static_cast<float>(textures.monsterSheet.height) / SHEET_ROWS;

            int sheetRow = 0;
            bool flipX = false;
            switch (monster.getFacing()) {
                case MonsterFacing::DOWN:  sheetRow = 0; flipX = false; break;
                case MonsterFacing::UP:    sheetRow = 1; flipX = false; break;
                case MonsterFacing::RIGHT: sheetRow = 2; flipX = false; break;
                case MonsterFacing::LEFT:  sheetRow = 2; flipX = true;  break;
            }

            Rectangle src{
                monster.getAnimFrame() * cellW,
                sheetRow * cellH,
                flipX ? -cellW : cellW,
                cellH
            };

            float mSize = TILE_SIZE * 0.96f;
            Rectangle dst{
                mPos.x - mSize * 0.5f,
                mPos.y + 20.0f - mSize,
                mSize,
                mSize
            };

            // State-tinted ominous aura around the stalker.
            Color aura = Color{180, 30, 40, 45};
            if (monster.getState() == MonsterState::CHASE) aura = Color{240, 35, 45, 95};
            else if (monster.getState() == MonsterState::LURE) aura = Color{110, 215, 240, 70};
            else if (monster.getState() == MonsterState::ALERTED) aura = Color{240, 155, 45, 75};

            drawCircleGradientCompat(mPos, TILE_SIZE * 1.15f, aura, BLANK);
            DrawEllipse(static_cast<int>(mPos.x), static_cast<int>(mPos.y + 18.0f), 17.0f, 6.0f, Color{0, 0, 0, 140});
            DrawTexturePro(textures.monsterSheet, src, dst, {0.0f, 0.0f}, 0.0f, WHITE);
        }

        // 5. World-Space Debug Overlays (BFS path, LOS ray, chase-break radius, tile markers).
        if (debugMode) {
            GridPos s = maze.getStart();
            DrawRectangleLinesEx(
                Rectangle{s.col * TILE_SIZE + 2.0f, s.row * TILE_SIZE + 2.0f, TILE_SIZE - 4.0f, TILE_SIZE - 4.0f},
                3.0f, Color{80, 185, 255, 230}
            );
            GridPos ex = maze.getExit();
            DrawRectangleLinesEx(
                Rectangle{ex.col * TILE_SIZE + 2.0f, ex.row * TILE_SIZE + 2.0f, TILE_SIZE - 4.0f, TILE_SIZE - 4.0f},
                3.0f, exitUnlocked ? Color{90, 255, 190, 240} : Color{255, 80, 90, 245}
            );
            for (int r = 0; r < maze.getRows(); ++r) {
                for (int c = 0; c < maze.getCols(); ++c) {
                    if (maze.at(r, c) == Cell::CHEST) {
                        DrawRectangleLinesEx(
                            Rectangle{c * TILE_SIZE + 4.0f, r * TILE_SIZE + 4.0f, TILE_SIZE - 8.0f, TILE_SIZE - 8.0f},
                            3.0f, Color{255, 200, 75, 235}
                        );
                    }
                }
            }

            // Monster BFS path visualization.
            const auto& path = monster.getPath();
            Color pathCol = Color{180, 130, 255, 210};
            if (monster.getState() == MonsterState::LURE) pathCol = Color{120, 235, 255, 230};
            else if (monster.getState() == MonsterState::CHASE) pathCol = Color{255, 70, 80, 235};
            else if (monster.getState() == MonsterState::ALERTED) pathCol = Color{255, 175, 65, 230};

            for (size_t i = monster.getPathIndex(); i + 1 < path.size(); ++i) {
                DrawLineEx(cellCenter(path[i]), cellCenter(path[i + 1]), 4.0f, pathCol);
            }
            if (monster.getPathIndex() < path.size()) {
                DrawLineEx(monster.getPos(), cellCenter(path[monster.getPathIndex()]), 4.0f, pathCol);
            }
            Vector2 goalPt = cellCenter(monster.getTargetCell());
            DrawCircle(static_cast<int>(goalPt.x), static_cast<int>(goalPt.y), 8.0f, pathCol);

            // Monster LOS ray & chase-break radius.
            DrawLineEx(
                monster.getPos(),
                player.pos,
                2.5f,
                monsterHasLos ? Color{255, 70, 70, 220} : Color{150, 150, 170, 95}
            );
            if (monster.getState() == MonsterState::CHASE) {
                DrawCircleLines(
                    static_cast<int>(monster.getPos().x),
                    static_cast<int>(monster.getPos().y),
                    levelCfg.chaseBreakRadiusTiles * TILE_SIZE,
                    Color{255, 85, 85, 130}
                );
            }

            // Player hitbox.
            DrawRectangleLinesEx(
                Rectangle{
                    player.pos.x - player.halfW,
                    player.pos.y - player.halfH,
                    player.halfW * 2.0f,
                    player.halfH * 2.0f
                },
                2.5f, Color{80, 255, 110, 240}
            );
        }

        EndMode2D();

        // 6. Screen-space horror lantern darkness overlay (paused in Debug Mode).
        if (lanternEnabled && !debugMode && phase == GamePhase::PLAYING) {
            Vector2 playerScreen = GetWorldToScreen2D(player.pos, camera);
            float overlaySize = std::max(static_cast<float>(viewW), static_cast<float>(viewH)) * 1.45f;
            float left = playerScreen.x - overlaySize * 0.5f;
            float top = playerScreen.y - overlaySize * 0.5f;
            float right = left + overlaySize;
            float bottom = top + overlaySize;

            Rectangle src{
                0.0f, 0.0f,
                static_cast<float>(textures.lanternOverlay.width),
                static_cast<float>(textures.lanternOverlay.height)
            };
            Rectangle dst{left, top, overlaySize, overlaySize};
            DrawTexturePro(textures.lanternOverlay, src, dst, {0.0f, 0.0f}, 0.0f, WHITE);

            Color edgeDark{5, 4, 10, 224};
            if (top > 0.0f)     DrawRectangle(0, 0, viewW, static_cast<int>(std::ceil(top)), edgeDark);
            if (bottom < viewH) DrawRectangle(0, static_cast<int>(std::floor(bottom)), viewW, viewH - static_cast<int>(std::floor(bottom)), edgeDark);
            if (left > 0.0f)    DrawRectangle(0, static_cast<int>(std::max(0.0f, top)), static_cast<int>(std::ceil(left)), static_cast<int>(std::ceil(std::min<float>(viewH, bottom) - std::max(0.0f, top))), edgeDark);
            if (right < viewW)  DrawRectangle(static_cast<int>(std::floor(right)), static_cast<int>(std::max(0.0f, top)), viewW - static_cast<int>(std::floor(right)), static_cast<int>(std::ceil(std::min<float>(viewH, bottom) - std::max(0.0f, top))), edgeDark);

            // Subtle red danger border pulse when monster is chasing or close.
            float distTiles = std::hypot(monster.getPos().x - player.pos.x, monster.getPos().y - player.pos.y) / TILE_SIZE;
            if (monster.getState() == MonsterState::CHASE || distTiles < 6.0f) {
                float dangerIntensity = (monster.getState() == MonsterState::CHASE)
                    ? 0.55f + 0.45f * std::sin(timeSec * 9.0f)
                    : std::clamp(1.0f - distTiles / 6.0f, 0.0f, 1.0f) * 0.6f;
                unsigned char borderAlpha = static_cast<unsigned char>(dangerIntensity * 115.0f);
                DrawRectangleLinesEx(
                    Rectangle{0, 0, static_cast<float>(viewW), static_cast<float>(viewH)},
                    10.0f * uiScale,
                    Color{185, 20, 30, borderAlpha}
                );
            }
        }

        // 7. HUD / Debug Sidebar.
        if (phase != GamePhase::JUMPSCARE) {
            if (!debugMode) {
                // Top-left HUD Panel.
                const char* lvlText = TextFormat("LVL %d/%d", currentLevel, MAX_LEVELS);
                const char* keyText = (maze.getTotalChests() == 0)
                    ? "   |   KEYS: NONE"
                    : TextFormat("   |   KEYS: %d/%d", keysCollected, maze.getTotalChests());
                const char* exitStatus = exitUnlocked ? "   |   EXIT: OPEN" : "   |   EXIT: LOCKED";
                const char* staminaLabel = player.exhausted ? "EXHAUSTED" : "STAMINA";
                const char* lureText = activeLure.active
                    ? TextFormat("LURES: %d   [ACTIVE: %.1fs]", luresRemaining, std::max(0.0f, activeLure.timer))
                    : TextFormat("LURES: %d   (SPACE to drop 5s decoy)", luresRemaining);
                const char* hintText = audio.muted
                    ? "Arrows: Move | Shift: Run | Space: Lure | M: Unmute | Ctrl+D: Debug"
                    : "Arrows: Move | Shift: Run | Space: Lure | M: Mute | Ctrl+D: Debug";

                int titleFont = static_cast<int>(std::round(20.0f * uiScale));
                int smallFont = static_cast<int>(std::round(13.0f * uiScale));
                int hintFont  = static_cast<int>(std::round(13.0f * uiScale));
                int pad       = static_cast<int>(std::round(16.0f * uiScale));
                int innerPad  = static_cast<int>(std::round(13.0f * uiScale));
                int barH      = static_cast<int>(std::round(11.0f * uiScale));
                int gap       = static_cast<int>(std::round(7.0f * uiScale));

                int lvlW    = MeasureText(lvlText, titleFont);
                int keyW    = MeasureText(keyText, titleFont);
                int statusW = MeasureText(exitStatus, titleFont);
                int lureW   = MeasureText(lureText, smallFont);
                int hintW   = MeasureText(hintText, hintFont);
                int boxW    = std::max({lvlW + keyW + statusW, lureW, hintW}) + innerPad * 2;
                int boxH    = innerPad * 2 + titleFont + gap + std::max(smallFont, barH) + gap + smallFont + gap + hintFont;

                DrawRectangle(pad, pad, boxW, boxH, Color{10, 8, 15, 200});
                DrawRectangleLinesEx(
                    Rectangle{static_cast<float>(pad), static_cast<float>(pad), static_cast<float>(boxW), static_cast<float>(boxH)},
                    std::max(1.0f, uiScale),
                    exitUnlocked ? Color{70, 175, 145, 235} : Color{95, 40, 45, 225}
                );

                int x0 = pad + innerPad;
                int y0 = pad + innerPad;
                DrawText(lvlText, x0, y0, titleFont, Color{240, 120, 120, 255});
                DrawText(keyText, x0 + lvlW, y0, titleFont, Color{230, 190, 120, 255});
                DrawText(exitStatus, x0 + lvlW + keyW, y0, titleFont, exitUnlocked ? Color{115, 245, 200, 255} : Color{215, 85, 90, 255});

                // Stamina row.
                int rowY = y0 + titleFont + gap;
                int labelAreaW = MeasureText("EXHAUSTED", smallFont) + static_cast<int>(std::round(10.0f * uiScale));
                float staminaFrac = std::clamp(player.stamina / MAX_STAMINA, 0.0f, 1.0f);
                bool lowOrExhausted = player.exhausted || staminaFrac < 0.28f;
                float warnPulse = 0.72f + 0.28f * std::sin(timeSec * 8.0f);

                DrawText(
                    staminaLabel, x0, rowY, smallFont,
                    lowOrExhausted ? Color{static_cast<unsigned char>(235 * warnPulse), 75, 80, 255} : Color{205, 190, 165, 255}
                );

                float barX = static_cast<float>(x0 + labelAreaW);
                float barW = static_cast<float>(boxW - innerPad * 2 - labelAreaW);
                Rectangle barBg{barX, static_cast<float>(rowY + 1), barW, static_cast<float>(barH)};
                DrawRectangleRounded(barBg, 0.35f, 4, Color{28, 24, 38, 240});
                if (staminaFrac > 0.001f) {
                    Color fillCol = lowOrExhausted
                        ? Color{215, 65, 70, 255}
                        : (player.sprinting ? Color{245, 200, 115, 255} : Color{205, 160, 88, 255});
                    DrawRectangleRounded(Rectangle{barX, barBg.y, barW * staminaFrac, barBg.height}, 0.35f, 4, fillCol);
                }
                if (player.exhausted) {
                    float threshX = barX + barW * (EXHAUSTION_RECOVERY / MAX_STAMINA);
                    DrawLineEx({threshX, barBg.y}, {threshX, barBg.y + barBg.height}, std::max(1.5f, uiScale), Color{245, 220, 220, 200});
                }
                drawRoundedLinesCompat(barBg, 0.35f, 4, std::max(1.0f, uiScale * 0.85f), Color{95, 78, 88, 210});

                // Lure row.
                int lureY = rowY + std::max(smallFont, barH) + gap;
                DrawText(
                    lureText, x0, lureY, smallFont,
                    activeLure.active ? Color{140, 235, 250, 255} : Color{215, 205, 175, 255}
                );

                // Hint row.
                int hintY = lureY + smallFont + gap;
                DrawText(hintText, x0, hintY, hintFont, Color{175, 170, 190, 255});

                // Top-Right Countdown Timer Box.
                int totalSec = std::max(0, static_cast<int>(std::ceil(timeRemaining)));
                int mins = totalSec / 60;
                int secs = totalSec % 60;
                const char* timerStr = TextFormat("TIME  %02d:%02d", mins, secs);
                int timerFont = static_cast<int>(std::round(24.0f * uiScale));
                int tw = MeasureText(timerStr, timerFont);
                int tBoxW = tw + innerPad * 2;
                int tBoxH = timerFont + innerPad * 2;
                int tx = viewW - tBoxW - pad;
                int ty = pad;
                bool lowTime = (timeRemaining <= 15.0f);
                float tPulse = lowTime ? (0.65f + 0.35f * std::sin(timeSec * 10.0f)) : 1.0f;

                DrawRectangle(tx, ty, tBoxW, tBoxH, Color{10, 8, 15, 205});
                DrawRectangleLinesEx(
                    Rectangle{static_cast<float>(tx), static_cast<float>(ty), static_cast<float>(tBoxW), static_cast<float>(tBoxH)},
                    std::max(1.0f, uiScale),
                    lowTime ? Color{235, 65, 70, 240} : Color{95, 40, 45, 225}
                );
                DrawText(
                    timerStr, tx + innerPad, ty + innerPad, timerFont,
                    lowTime ? Color{static_cast<unsigned char>(255 * tPulse), 85, 85, 255} : Color{235, 220, 195, 255}
                );
            } else {
                // Debug Mode Sidebar.
                DrawRectangleRec(debugPanel, Color{14, 12, 20, 240});
                DrawRectangleLinesEx(debugPanel, std::max(1.5f, 1.5f * uiScale), Color{150, 50, 60, 240});

                int h1Font = static_cast<int>(std::round(22.0f * uiScale));
                int labelFont = static_cast<int>(std::round(15.0f * uiScale));
                int smallFont = static_cast<int>(std::round(13.0f * uiScale));

                DrawText(TextFormat("DEBUG MODE (LVL %d/%d)", currentLevel, MAX_LEVELS), static_cast<int>(innerX), static_cast<int>(debugPanel.y + 16.0f * uiScale), h1Font, Color{255, 110, 110, 255});
                DrawText("Ctrl+D to close  |  Space: Lure", static_cast<int>(innerX), static_cast<int>(debugPanel.y + 44.0f * uiScale), smallFont, Color{170, 165, 185, 255});

                DrawLineEx(
                    {innerX, debugPanel.y + 70.0f * uiScale},
                    {innerX + innerW, debugPanel.y + 70.0f * uiScale},
                    std::max(1.0f, uiScale),
                    Color{70, 45, 55, 200}
                );

                // Prev / Next Level buttons.
                if (drawButton(prevLvlBtn, "< Prev Lvl", smallFont, uiScale, mousePos,
                               Color{45, 36, 58, 255}, Color{72, 56, 90, 255}, Color{95, 70, 115, 255}, Color{125, 100, 145, 230})) {
                    loadLevel(currentLevel > 1 ? currentLevel - 1 : MAX_LEVELS);
                }
                if (drawButton(nextLvlBtn, "Next Lvl >", smallFont, uiScale, mousePos,
                               Color{45, 36, 58, 255}, Color{72, 56, 90, 255}, Color{95, 70, 115, 255}, Color{125, 100, 145, 230})) {
                    loadLevel(currentLevel < MAX_LEVELS ? currentLevel + 1 : 1);
                }

                // Speed Slider.
                DrawText(
                    TextFormat("Walk Speed: %.0f px/s", player.speed),
                    static_cast<int>(innerX),
                    static_cast<int>(speedTrack.y - 24.0f * uiScale),
                    labelFont,
                    Color{235, 215, 180, 255}
                );

                float t = std::clamp((player.speed - sliderMin) / (sliderMax - sliderMin), 0.0f, 1.0f);
                DrawRectangleRounded(speedTrack, 0.5f, 6, Color{42, 38, 54, 255});
                DrawRectangleRounded(Rectangle{speedTrack.x, speedTrack.y, speedTrack.width * t, speedTrack.height}, 0.5f, 6, Color{195, 65, 75, 255});
                float knobX = speedTrack.x + speedTrack.width * t;
                float knobY = speedTrack.y + speedTrack.height * 0.5f;
                float knobR = (draggingSpeedSlider ? 10.5f : 9.0f) * uiScale;
                DrawCircle(static_cast<int>(knobX), static_cast<int>(knobY), knobR, Color{240, 210, 155, 255});
                DrawCircleLines(static_cast<int>(knobX), static_cast<int>(knobY), knobR, Color{25, 18, 28, 255});

                if (drawButton(resetSpeedBtn, "Reset Speed (180)", smallFont, uiScale, mousePos,
                               Color{40, 34, 52, 255}, Color{68, 55, 78, 255}, Color{85, 68, 95, 255}, Color{110, 90, 125, 230})) {
                    player.speed = DEFAULT_WALK_SPEED;
                }
                if (drawButton(regenBtn, "Generate New Maze", labelFont, uiScale, mousePos,
                               Color{105, 32, 42, 255}, Color{145, 42, 52, 255}, Color{170, 45, 55, 255}, Color{220, 110, 115, 240})) {
                    loadLevel(currentLevel);
                }
                if (drawButton(alertBtn, "Simulate Chest Alert", smallFont, uiScale, mousePos,
                               Color{105, 68, 24, 255}, Color{145, 92, 32, 255}, Color{175, 112, 38, 255}, Color{235, 175, 85, 235})) {
                    GridPos alertTarget{
                        static_cast<int>(std::floor(player.pos.y / TILE_SIZE)),
                        static_cast<int>(std::floor(player.pos.x / TILE_SIZE))
                    };
                    // Prefer an uncollected chest if one exists; otherwise alert to player's current tile.
                    for (int r = 1; r < maze.getRows() - 1; ++r) {
                        bool found = false;
                        for (int c = 1; c < maze.getCols() - 1; ++c) {
                            if (maze.at(r, c) == Cell::CHEST) {
                                alertTarget = {r, c};
                                found = true;
                                break;
                            }
                        }
                        if (found) break;
                    }
                    monster.triggerAlert(alertTarget);
                    showBanner(TextFormat("DEBUG: Monster ALERTED to (%d, %d)!", alertTarget.row, alertTarget.col), Color{255, 185, 75, 255}, 3.0f);
                }
                if (drawButton(timerBtn, timerPaused ? "Resume Timer" : "Pause Timer", smallFont, uiScale, mousePos,
                               Color{38, 52, 62, 255}, Color{54, 76, 92, 255}, Color{70, 95, 115, 255}, Color{110, 165, 195, 230})) {
                    timerPaused = !timerPaused;
                }

                // Telemetry readout.
                float infoY = timerBtn.y + timerBtn.height + 22.0f * uiScale;
                float step = 21.0f * uiScale;
                int pRow = static_cast<int>(std::floor(player.pos.y / TILE_SIZE));
                int pCol = static_cast<int>(std::floor(player.pos.x / TILE_SIZE));

                DrawLineEx({innerX, infoY - 10.0f * uiScale}, {innerX + innerW, infoY - 10.0f * uiScale}, std::max(1.0f, uiScale), Color{70, 45, 55, 200});

                Color mStateCol = Color{180, 150, 240, 255};
                if (monster.getState() == MonsterState::LURE) mStateCol = Color{125, 235, 255, 255};
                else if (monster.getState() == MonsterState::CHASE) mStateCol = Color{255, 85, 90, 255};
                else if (monster.getState() == MonsterState::ALERTED) mStateCol = Color{255, 185, 75, 255};

                int totalSec = std::max(0, static_cast<int>(std::ceil(timeRemaining)));
                DrawText(TextFormat("FPS: %d  |  Time: %02d:%02d%s", GetFPS(), totalSec / 60, totalSec % 60, timerPaused ? " [P]" : ""), static_cast<int>(innerX), static_cast<int>(infoY), smallFont, Color{190, 210, 195, 255});
                DrawText(TextFormat("Monster: %s%s", Monster::stateName(monster.getState()), monsterHasLos ? " [LOS]" : ""), static_cast<int>(innerX), static_cast<int>(infoY + step), smallFont, mStateCol);
                DrawText(TextFormat("M-Spd: %.0f / %.0f / %.0f", levelCfg.monsterSearchSpeed, levelCfg.monsterInvestigateSpeed, levelCfg.monsterChaseSpeed), static_cast<int>(innerX), static_cast<int>(infoY + step * 2), smallFont, Color{215, 180, 185, 255});
                DrawText(TextFormat("Lures: %d%s", luresRemaining, activeLure.active ? TextFormat(" (%.1fs)", activeLure.timer) : ""), static_cast<int>(innerX), static_cast<int>(infoY + step * 3), smallFont, Color{140, 230, 245, 255});
                DrawText(TextFormat("Stamina: %.0f%%%s", player.stamina, player.exhausted ? " [EXH]" : ""), static_cast<int>(innerX), static_cast<int>(infoY + step * 4), smallFont, player.exhausted ? Color{255, 95, 100, 255} : Color{235, 195, 115, 255});
                DrawText(TextFormat("Grid: %dx%d  (Loops: %d)", maze.getRows(), maze.getCols(), maze.getLoopsAdded()), static_cast<int>(innerX), static_cast<int>(infoY + step * 5), smallFont, Color{195, 190, 210, 255});
                DrawText(TextFormat("Player: (%d,%d)  Exit: (%d,%d)", pRow, pCol, maze.getExit().row, maze.getExit().col), static_cast<int>(innerX), static_cast<int>(infoY + step * 6), smallFont, Color{110, 245, 140, 255});
                DrawText(TextFormat("Keys: %d/%d  (%s)", keysCollected, maze.getTotalChests(), exitUnlocked ? "OPEN" : "LOCKED"), static_cast<int>(innerX), static_cast<int>(infoY + step * 7), smallFont, exitUnlocked ? Color{100, 255, 195, 255} : Color{255, 195, 95, 255});
            }

            // Bottom Lore / Status Banner.
            if (bannerTimer > 0.0f && !bannerText.empty() && phase == GamePhase::PLAYING) {
                float fade = std::min(1.0f, bannerTimer / 0.7f);
                int fontSize = static_cast<int>(std::round(16.0f * uiScale));
                int textW = MeasureText(bannerText.c_str(), fontSize);
                int padX = static_cast<int>(std::round(20.0f * uiScale));
                int padY = static_cast<int>(std::round(11.0f * uiScale));
                int bw = textW + padX * 2;
                int bh = fontSize + padY * 2;
                int centerX = debugMode ? static_cast<int>(debugPanel.x * 0.5f) : viewW / 2;
                int bx = std::max(12, centerX - bw / 2);
                int by = viewH - bh - static_cast<int>(std::round(22.0f * uiScale));

                Color bg{10, 8, 16, static_cast<unsigned char>(215 * fade)};
                Color border{bannerColor.r, bannerColor.g, bannerColor.b, static_cast<unsigned char>(210 * fade)};
                Color fg{bannerColor.r, bannerColor.g, bannerColor.b, static_cast<unsigned char>(255 * fade)};

                DrawRectangle(bx, by, bw, bh, bg);
                DrawRectangleLinesEx(Rectangle{static_cast<float>(bx), static_cast<float>(by), static_cast<float>(bw), static_cast<float>(bh)}, std::max(1.0f, uiScale), border);
                DrawText(bannerText.c_str(), bx + padX, by + padY, fontSize, fg);
            }
        }

        // 8. Full-Screen Animated JUMPSCARE Sequence.
        if (phase == GamePhase::JUMPSCARE) {
            float elapsed = JUMPSCARE_DURATION - jumpscareTimer;
            float progress = std::clamp(elapsed / JUMPSCARE_DURATION, 0.0f, 1.0f);

            // Rapidly lunge from Frame 1 (reaching out of shadow) into Frame 2 (extreme close-up scream)
            // with violent micro-flicker and screen shake.
            bool useFrame2 = (elapsed >= 0.14f) && ((static_cast<int>(elapsed * 22.0f) % 5) != 0);
            const Texture2D& jsTex = useFrame2 ? textures.jumpscare2 : textures.jumpscare1;

            float zoomLunge = 0.92f + 0.34f * std::min(1.0f, progress * 2.2f);
            float shakeAmp = (1.0f - progress * 0.45f) * 28.0f * uiScale;
            float shakeX = static_cast<float>(GetRandomValue(-100, 100)) * 0.01f * shakeAmp;
            float shakeY = static_cast<float>(GetRandomValue(-100, 100)) * 0.01f * shakeAmp;

            float scaleFit = std::max(
                static_cast<float>(viewW) / static_cast<float>(jsTex.width),
                static_cast<float>(viewH) / static_cast<float>(jsTex.height)
            ) * zoomLunge;
            float drawW = jsTex.width * scaleFit;
            float drawH = jsTex.height * scaleFit;

            DrawRectangle(0, 0, viewW, viewH, BLACK);

            // Intense crimson/white horror strobe tint on impact.
            bool strobe = (static_cast<int>(elapsed * 30.0f) % 4 == 0);
            Color tint = strobe ? Color{255, 195, 195, 255} : WHITE;
            Rectangle src{0, 0, static_cast<float>(jsTex.width), static_cast<float>(jsTex.height)};
            Rectangle dst{(viewW - drawW) * 0.5f + shakeX, (viewH - drawH) * 0.5f + shakeY, drawW, drawH};
            DrawTexturePro(jsTex, src, dst, {0, 0}, 0.0f, tint);

            if (elapsed < 0.12f || strobe) {
                unsigned char flashAlpha = static_cast<unsigned char>(elapsed < 0.12f ? 110 : 48);
                DrawRectangle(0, 0, viewW, viewH, Color{190, 15, 25, flashAlpha});
            }
        }

        // 9. End-of-Level / Game Over / Final Victory Overlays.
        if (phase == GamePhase::GAME_OVER) {
            DrawRectangle(0, 0, viewW, viewH, Color{8, 2, 4, 215});
            const char* title = timeExpired ? "TIME EXPIRED - CLAIMED BY THE DARK" : "CAPTURED BY THE STALKER";
            const char* sub1 = TextFormat("Level %d / %d  |  Keys Recovered: %d / %d", currentLevel, MAX_LEVELS, keysCollected, maze.getTotalChests());
            const char* sub2 = TextFormat("Press ENTER or R to Retry Level %d   |   Shift+R for Level 1", currentLevel);

            int tFont = static_cast<int>(std::round(40.0f * uiScale));
            int sFont = static_cast<int>(std::round(20.0f * uiScale));
            DrawText(title, (viewW - MeasureText(title, tFont)) / 2, viewH / 2 - tFont - static_cast<int>(16 * uiScale), tFont, Color{240, 75, 80, 255});
            DrawText(sub1,  (viewW - MeasureText(sub1, sFont))  / 2, viewH / 2 + static_cast<int>(8 * uiScale), sFont, Color{225, 200, 190, 255});
            DrawText(sub2,  (viewW - MeasureText(sub2, sFont))  / 2, viewH / 2 + static_cast<int>(44 * uiScale), sFont, Color{185, 180, 195, 255});
        } else if (phase == GamePhase::LEVEL_CLEAR) {
            DrawRectangle(0, 0, viewW, viewH, Color{4, 10, 12, 205});
            LevelConfig nextCfg = getLevelConfig(currentLevel + 1);
            int remSec = std::max(0, static_cast<int>(std::ceil(timeRemaining)));
            const char* title = TextFormat("LEVEL %d CLEARED!", currentLevel);
            const char* sub1 = TextFormat("Time Left: %02d:%02d   |   Next: Level %d (%dx%d maze, %d chest%s, %d lures)",
                                          remSec / 60, remSec % 60, nextCfg.level, nextCfg.rows, nextCfg.cols,
                                          nextCfg.chestCount, nextCfg.chestCount == 1 ? "" : "s", nextCfg.lureCount);
            const char* sub2 = TextFormat("Press ENTER to Descend to Level %d", currentLevel + 1);

            int tFont = static_cast<int>(std::round(44.0f * uiScale));
            int sFont = static_cast<int>(std::round(20.0f * uiScale));
            DrawText(title, (viewW - MeasureText(title, tFont)) / 2, viewH / 2 - tFont - static_cast<int>(16 * uiScale), tFont, Color{140, 245, 205, 255});
            DrawText(sub1,  (viewW - MeasureText(sub1, sFont))  / 2, viewH / 2 + static_cast<int>(8 * uiScale), sFont, Color{225, 220, 230, 255});
            DrawText(sub2,  (viewW - MeasureText(sub2, sFont))  / 2, viewH / 2 + static_cast<int>(44 * uiScale), sFont, Color{235, 200, 130, 255});
        } else if (phase == GamePhase::VICTORY) {
            DrawRectangle(0, 0, viewW, viewH, Color{5, 8, 12, 215});
            const char* title = "ALL 10 LEVELS CLEARED - FACE THE CONFESSOR";
            const char* sub = "You survived the labyrinth and recovered every truth. Press ENTER or R to play again.";
            int tFont = static_cast<int>(std::round(38.0f * uiScale));
            int sFont = static_cast<int>(std::round(20.0f * uiScale));
            DrawText(title, (viewW - MeasureText(title, tFont)) / 2, viewH / 2 - tFont, tFont, Color{165, 245, 215, 255});
            DrawText(sub,   (viewW - MeasureText(sub, sFont))   / 2, viewH / 2 + static_cast<int>(18 * uiScale), sFont, Color{225, 220, 230, 255});
        }

        EndDrawing();
    }

    UnloadTexture(textures.wall);
    UnloadTexture(textures.floor);
    UnloadTexture(textures.chest);
    UnloadTexture(textures.exit);
    UnloadTexture(textures.playerSheet);
    UnloadTexture(textures.playerRunSheet);
    UnloadTexture(textures.monsterSheet);
    UnloadTexture(textures.lure);
    UnloadTexture(textures.jumpscare1);
    UnloadTexture(textures.jumpscare2);
    UnloadTexture(textures.lanternOverlay);

    for (auto& s : audio.walkSteps) UnloadSound(s);
    for (auto& s : audio.runSteps) UnloadSound(s);
    UnloadSound(audio.exhaustedSfx);
    UnloadSound(audio.wallBump);
    UnloadSound(audio.doorLocked);
    UnloadSound(audio.doorUnlock);
    UnloadSound(audio.chestOpen);
    UnloadSound(audio.exitEscape);
    UnloadSound(audio.lureActive);
    UnloadSound(audio.chaseSting);
    UnloadSound(audio.monsterStep);
    UnloadSound(audio.heartbeat);
    UnloadSound(audio.jumpscare);
    UnloadSound(audio.levelClear);
    UnloadSound(audio.timerTick);
    UnloadMusicStream(audio.ambience);
    CloseAudioDevice();

    CloseWindow();
    return 0;
}
