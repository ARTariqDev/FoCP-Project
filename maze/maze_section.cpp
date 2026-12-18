#include "maze_section.hpp"
#include "maze.hpp"
#include "levels.hpp"
#include "../monster/monster.hpp"
#include "../ui_fonts.hpp"
#include "raylib.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <string>
#include <vector>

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
    Texture2D torchSheet{};
    Texture2D bloodStain{};
    Texture2D bones{};
    Texture2D cobweb{};
    Texture2D chains{};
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
    std::array<Sound, 3> monsterSteps{};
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

void setSoundPanCompat(Sound s, float panLeftToRight) {
    float p = std::clamp(panLeftToRight, -1.0f, 1.0f);
#if defined(RAYLIB_VERSION_MAJOR) && (RAYLIB_VERSION_MAJOR >= 6)
    SetSoundPan(s, p);
#else
    // raylib 5.x uses 0.5 = center, 1.0 = left, 0.0 = right.
    SetSoundPan(s, 0.5f - p * 0.5f);
#endif
}

MazeDecor generateMazeDecor(const Maze& maze) {
    MazeDecor decor;
    static std::random_device rd;
    static std::mt19937 rng(rd());
    std::uniform_real_distribution<float> u01(0.0f, 1.0f);

    int rows = maze.getRows();
    int cols = maze.getCols();
    GridPos start = maze.getStart();
    GridPos mSpawn = maze.getMonsterSpawn();

    // 1. Place animated flickering wall torches & iron shackles along north-facing walls.
    std::vector<GridPos> northWalls;
    for (int r = 0; r < rows - 1; ++r) {
        for (int c = 1; c < cols - 1; ++c) {
            if (maze.at(r, c) == Cell::WALL && maze.at(r + 1, c) == Cell::FLOOR) {
                northWalls.push_back({r, c});
            }
        }
    }
    std::shuffle(northWalls.begin(), northWalls.end(), rng);

    for (const auto& w : northWalls) {
        bool nearTorch = false;
        for (const auto& t : decor.torches) {
            if (std::abs(w.row - t.row) + std::abs(w.col - t.col) < 5) {
                nearTorch = true;
                break;
            }
        }
        if (!nearTorch && u01(rng) < 0.42f) {
            decor.torches.push_back({w.row, w.col, u01(rng) * 10.0f});
        } else if (u01(rng) < 0.14f) {
            decor.chains.push_back(w);
        }
    }

    // 2. Floor decals (blood stains, skulls & bones, damp puddles, cracks) & corner cobwebs.
    for (int r = 1; r < rows - 1; ++r) {
        for (int c = 1; c < cols - 1; ++c) {
            Cell cell = maze.at(r, c);
            if (cell != Cell::FLOOR) continue;

            bool wallN = (maze.at(r - 1, c) == Cell::WALL);
            bool wallS = (maze.at(r + 1, c) == Cell::WALL);
            bool wallW = (maze.at(r, c - 1) == Cell::WALL);
            bool wallE = (maze.at(r, c + 1) == Cell::WALL);
            int wallCount = (wallN ? 1 : 0) + (wallS ? 1 : 0) + (wallW ? 1 : 0) + (wallE ? 1 : 0);

            // Corner cobwebs tucked cleanly into inner wall-wall corners.
            if (wallN && wallW && u01(rng) < 0.34f) decor.cobwebs.push_back({r, c, 0});
            if (wallN && wallE && u01(rng) < 0.34f) decor.cobwebs.push_back({r, c, 1});
            if (wallS && wallE && u01(rng) < 0.34f) decor.cobwebs.push_back({r, c, 2});
            if (wallS && wallW && u01(rng) < 0.34f) decor.cobwebs.push_back({r, c, 3});

            GridPos pos{r, c};
            if (pos == start || pos == mSpawn) continue;

            float roll = u01(rng);
            // Higher chance of gruesome blood stains or bones in dead ends.
            float bloodChance = (wallCount >= 3) ? 0.28f : 0.12f;
            float bonesChance = (wallCount >= 3) ? 0.22f : 0.06f;

            if (roll < bloodChance) {
                FloorDecal d;
                d.row = r;
                d.col = c;
                d.kind = FloorDecalKind::BLOOD;
                d.rotation = static_cast<float>(static_cast<int>(u01(rng) * 4) * 90);
                d.scale = 0.54f + u01(rng) * 0.34f;
                d.offsetX = (u01(rng) - 0.5f) * 14.0f;
                d.offsetY = (u01(rng) - 0.5f) * 14.0f;
                d.alpha = static_cast<unsigned char>(175 + u01(rng) * 55);
                d.flipX = (u01(rng) < 0.5f);
                decor.floorDecals.push_back(d);
            } else if (roll < bloodChance + bonesChance) {
                FloorDecal d;
                d.row = r;
                d.col = c;
                d.kind = FloorDecalKind::BONES;
                d.rotation = 0.0f;
                d.scale = 0.48f + u01(rng) * 0.20f;
                d.offsetX = (u01(rng) - 0.5f) * 14.0f;
                d.offsetY = (u01(rng) - 0.5f) * 12.0f;
                d.alpha = static_cast<unsigned char>(215 + u01(rng) * 35);
                d.flipX = (u01(rng) < 0.5f);
                decor.floorDecals.push_back(d);
            } else if (roll < bloodChance + bonesChance + 0.09f) {
                FloorDecal d;
                d.row = r;
                d.col = c;
                d.kind = FloorDecalKind::PUDDLE;
                d.scale = 0.45f + u01(rng) * 0.35f;
                d.offsetX = (u01(rng) - 0.5f) * 16.0f;
                d.offsetY = (u01(rng) - 0.5f) * 16.0f;
                d.alpha = static_cast<unsigned char>(85 + u01(rng) * 45);
                decor.floorDecals.push_back(d);
            } else if (roll < bloodChance + bonesChance + 0.18f) {
                FloorDecal d;
                d.row = r;
                d.col = c;
                d.kind = FloorDecalKind::CRACK;
                d.rotation = static_cast<float>(static_cast<int>(u01(rng) * 4) * 90);
                d.scale = 0.6f + u01(rng) * 0.3f;
                d.offsetX = (u01(rng) - 0.5f) * 12.0f;
                d.offsetY = (u01(rng) - 0.5f) * 12.0f;
                d.alpha = 140;
                decor.floorDecals.push_back(d);
            }
        }
    }

    return decor;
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

MazeSessionExit RunMazeSection(int startLevel, const MazeCallbacks& callbacks) {
    // Shared Raylib window and audio device are already initialized by the caller.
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

    audio.monsterSteps[0] = loadSfx("assets/sfx/monster_step_1.wav");
    audio.monsterSteps[1] = loadSfx("assets/sfx/monster_step_2.wav");
    audio.monsterSteps[2] = loadSfx("assets/sfx/monster_step_3.wav");
    for (auto& s : audio.monsterSteps) SetSoundVolume(s, 0.85f);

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
    textures.torchSheet = loadSprite("maze/assets/torch_sheet.png");
    textures.bloodStain = loadSprite("maze/assets/blood_stain.png");
    textures.bones = loadSprite("maze/assets/bones.png");
    textures.cobweb = loadSprite("maze/assets/cobweb.png");
    textures.chains = loadSprite("maze/assets/chains.png");
    textures.playerSheet = loadSprite("assets/player_sheet.png");
    textures.playerRunSheet = loadSprite("assets/player_run_sheet.png");
    textures.monsterSheet = loadSprite("monster/assets/monster_sheet.png");
    textures.lure = loadSprite("assets/lure.png");
    textures.jumpscare1 = loadSprite("monster/assets/jumpscare_1.png", TEXTURE_FILTER_BILINEAR);
    textures.jumpscare2 = loadSprite("monster/assets/jumpscare_2.png", TEXTURE_FILTER_BILINEAR);
    textures.lanternOverlay = createLanternOverlay(512);

    CleanFont pauseSerif = LoadCleanSerifFont(72);
    CleanFont pauseSans = LoadCleanSansFont(40);

    int currentLevel = std::clamp(startLevel, 1, MAX_LEVELS);
    LevelConfig levelCfg = getLevelConfig(currentLevel);
    Maze maze(levelCfg.rows, levelCfg.cols);
    MazeDecor decor;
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
    int monsterStepCounter = 0;

    bool timeExpired = false;
    float jumpscareTimer = 0.0f;
    float heartbeatTimer = 0.0f;
    float chestRetryCooldown = 0.0f;
    bool monsterHasLos = false;
    bool paused = false;
    int pauseSelected = 0;
    bool returnToMenu = false;
    bool exitGameRequested = false;
    bool externalWindowClosed = false;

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
        decor = generateMazeDecor(maze);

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

    loadLevel(startLevel);

    while (!WindowShouldClose() && !returnToMenu && !exitGameRequested && !externalWindowClosed) {
        float dt = std::min(GetFrameTime(), 0.05f);
        if (!paused) {
            UpdateMusicStream(audio.ambience);
        }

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
        // In Debug Mode, number keys 1-9 (and 0 for Level 10) jump directly to that level.
        if (debugMode) {
            for (int k = 1; k <= 9; ++k) {
                if (IsKeyPressed(KEY_ZERO + k)) {
                    loadLevel(k);
                }
            }
            if (IsKeyPressed(KEY_ZERO)) {
                loadLevel(10);
            }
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
        if ((IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) && phase == GamePhase::PLAYING) {
            paused = !paused;
            pauseSelected = 0;
            if (paused) {
                PauseMusicStream(audio.ambience);
                StopSound(audio.lureActive);
            } else {
                ResumeMusicStream(audio.ambience);
            }
        } else if (IsKeyPressed(KEY_ESCAPE) && phase != GamePhase::PLAYING && phase != GamePhase::JUMPSCARE) {
            returnToMenu = true;
            continue;
        }

        // Restart / level advance hotkeys depending on current phase (disabled while paused).
        if (!paused) {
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
        }

        float wheel = GetMouseWheelMove();
        if (!debugMode && phase == GamePhase::PLAYING && wheel != 0.0f) {
            userZoom = std::clamp(userZoom + wheel * 0.12f, 0.55f, 2.2f);
        }

        if (player.wallBumpCooldown > 0.0f) {
            player.wallBumpCooldown = std::max(0.0f, player.wallBumpCooldown - dt);
        }
        if (chestRetryCooldown > 0.0f) {
            chestRetryCooldown = std::max(0.0f, chestRetryCooldown - dt);
        }
        if (bannerTimer > 0.0f) {
            bannerTimer = std::max(0.0f, bannerTimer - dt);
        }

        bool exitUnlocked = (keysCollected >= maze.getTotalChests());

        // --- Gameplay Update (frozen while Pause Menu is open) ---
        if (phase == GamePhase::PLAYING && !paused) {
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

        if (phase == GamePhase::PLAYING && !paused) {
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

            for (int r = minRow; r <= maxRow && phase == GamePhase::PLAYING && !externalWindowClosed; ++r) {
                for (int c = minCol; c <= maxCol && phase == GamePhase::PLAYING && !externalWindowClosed; ++c) {
                    Cell cell = maze.at(r, c);
                    if (cell == Cell::CHEST && chestRetryCooldown <= 0.0f) {
                        bool chestPassed = true;
                        if (callbacks.onChestChallenge) {
                            PauseMusicStream(audio.ambience);
                            StopSound(audio.lureActive);
                            chestPassed = callbacks.onChestChallenge(currentLevel, &externalWindowClosed);
                            if (externalWindowClosed) break;

                            if (!chestPassed && callbacks.onPenaltyChallenge) {
                                callbacks.onPenaltyChallenge(currentLevel, &externalWindowClosed);
                                if (externalWindowClosed) break;
                            }
                            ResumeMusicStream(audio.ambience);
                        }

                        if (chestPassed) {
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
                        } else {
                            // Failed rhythm challenge: alert the stalker to this exact chest tile once maze resumes.
                            monster.triggerAlert({r, c});
                            chestRetryCooldown = 2.5f;
                            showBanner(
                                "RITUAL FAILED - The Stalker heard the chest! Run or press SPACE to lure!",
                                Color{245, 115, 115, 255},
                                4.5f
                            );
                        }
                    } else if (cell == Cell::EXIT && exitUnlocked) {
                        StopSound(audio.lureActive);
                        activeLure.active = false;
                        player.moving = false;
                        player.sprinting = false;
                        player.animFrame = 0;

                        // Automatically persist completed level progress to level.json.
                        if (callbacks.onLevelCompleted) {
                            callbacks.onLevelCompleted(currentLevel);
                        }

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
                MonsterUpdateEvents mEvents = monster.update(maze, levelCfg, player.pos, player.sprinting, TILE_SIZE, activeLure, dt);
                monsterHasLos = mEvents.hasLos;

                if (mEvents.capturedPlayer) {
                    triggerJumpscare(false);
                } else {
                    if (mEvents.enteredChase) {
                        PlaySound(audio.chaseSting);
                    }
                    float distTiles = std::hypot(monster.getPos().x - player.pos.x, monster.getPos().y - player.pos.y) / TILE_SIZE;
                    if (mEvents.stepped && distTiles < 13.5f) {
                        int mIdx = monsterStepCounter % static_cast<int>(audio.monsterSteps.size());
                        ++monsterStepCounter;
                        float proximity = std::clamp(1.0f - distTiles / 13.5f, 0.0f, 1.0f);
                        float vol = 0.14f + 0.84f * std::pow(proximity, 1.15f);
                        float pan = std::clamp((monster.getPos().x - player.pos.x) / (TILE_SIZE * 7.0f), -0.85f, 0.85f);
                        Sound& ms = audio.monsterSteps[mIdx];
                        SetSoundVolume(ms, vol);
                        setSoundPanCompat(ms, pan);
                        SetSoundPitch(ms, 0.92f + static_cast<float>(GetRandomValue(0, 14)) * 0.01f);
                        PlaySound(ms);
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

        float btnGap = 8.0f * uiScale;
        float halfBtnW = (innerW - btnGap) * 0.5f;

        Rectangle prevLvlBtn{innerX, debugPanel.y + 78.0f * uiScale, halfBtnW, 30.0f * uiScale};
        Rectangle nextLvlBtn{innerX + halfBtnW + btnGap, debugPanel.y + 78.0f * uiScale, halfBtnW, 30.0f * uiScale};

        // Direct 2x5 level jump grid (Levels 1..10).
        float gridTopY = prevLvlBtn.y + prevLvlBtn.height + 24.0f * uiScale;
        float cellGap = 6.0f * uiScale;
        float lvlBtnW = (innerW - cellGap * 4.0f) / 5.0f;
        float lvlBtnH = 26.0f * uiScale;
        float gridBottomY = gridTopY + lvlBtnH * 2.0f + cellGap;

        Rectangle speedTrack{innerX, gridBottomY + 34.0f * uiScale, innerW, 10.0f * uiScale};
        Rectangle speedHitbox{
            speedTrack.x - 10.0f * uiScale,
            speedTrack.y - 14.0f * uiScale,
            speedTrack.width + 20.0f * uiScale,
            speedTrack.height + 28.0f * uiScale
        };
        Rectangle resetSpeedBtn{innerX, speedTrack.y + 20.0f * uiScale, innerW, 28.0f * uiScale};
        Rectangle regenBtn{innerX, resetSpeedBtn.y + resetSpeedBtn.height + 8.0f * uiScale, innerW, 32.0f * uiScale};
        Rectangle alertBtn{innerX, regenBtn.y + regenBtn.height + 8.0f * uiScale, innerW, 32.0f * uiScale};
        Rectangle timerBtn{innerX, alertBtn.y + alertBtn.height + 8.0f * uiScale, innerW, 30.0f * uiScale};
        Rectangle testRhythmBtn{innerX, timerBtn.y + timerBtn.height + 8.0f * uiScale, halfBtnW, 28.0f * uiScale};
        Rectangle testPenaltyBtn{innerX + halfBtnW + btnGap, timerBtn.y + timerBtn.height + 8.0f * uiScale, halfBtnW, 28.0f * uiScale};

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

        // 1. Maze tiles + architectural drop shadows under north walls.
        for (int r = startRow; r <= endRow; ++r) {
            for (int c = startCol; c <= endCol; ++c) {
                Cell cell = maze.at(r, c);
                switch (cell) {
                    case Cell::WALL:
                        drawTile(textures.wall, r, c);
                        break;
                    case Cell::FLOOR:
                        drawTile(textures.floor, r, c);
                        if (maze.at(r - 1, c) == Cell::WALL) {
                            DrawRectangle(static_cast<int>(c * TILE_SIZE), static_cast<int>(r * TILE_SIZE),
                                          static_cast<int>(TILE_SIZE), 9, Color{0, 0, 0, 82});
                        }
                        break;
                    case Cell::CHEST:
                        drawTile(textures.floor, r, c);
                        if (maze.at(r - 1, c) == Cell::WALL) {
                            DrawRectangle(static_cast<int>(c * TILE_SIZE), static_cast<int>(r * TILE_SIZE),
                                          static_cast<int>(TILE_SIZE), 9, Color{0, 0, 0, 82});
                        }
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

        // 1b. Floor horror decals (blood stains, skulls & bones, damp puddles, cracks) & corner cobwebs.
        for (const auto& d : decor.floorDecals) {
            if (d.row < startRow || d.row > endRow || d.col < startCol || d.col > endCol) continue;
            Vector2 center = cellCenter({d.row, d.col});
            center.x += d.offsetX;
            center.y += d.offsetY;

            if (d.kind == FloorDecalKind::BLOOD) {
                float sz = TILE_SIZE * d.scale;
                float sw = d.flipX ? -static_cast<float>(textures.bloodStain.width) : static_cast<float>(textures.bloodStain.width);
                Rectangle src{0, 0, sw, static_cast<float>(textures.bloodStain.height)};
                Rectangle dst{center.x, center.y, sz, sz};
                DrawTexturePro(textures.bloodStain, src, dst, {sz * 0.5f, sz * 0.5f}, d.rotation, Color{210, 175, 175, d.alpha});
            } else if (d.kind == FloorDecalKind::BONES) {
                float sz = TILE_SIZE * d.scale;
                float sw = d.flipX ? -static_cast<float>(textures.bones.width) : static_cast<float>(textures.bones.width);
                Rectangle src{0, 0, sw, static_cast<float>(textures.bones.height)};
                Rectangle dst{center.x, center.y, sz, sz};
                DrawTexturePro(textures.bones, src, dst, {sz * 0.5f, sz * 0.5f}, 0.0f, Color{205, 195, 180, d.alpha});
            } else if (d.kind == FloorDecalKind::PUDDLE) {
                float rx = 14.0f * d.scale;
                float ry = 9.0f * d.scale;
                DrawEllipse(static_cast<int>(center.x), static_cast<int>(center.y), rx, ry, Color{14, 18, 28, d.alpha});
                DrawEllipse(static_cast<int>(center.x - rx * 0.25f), static_cast<int>(center.y - ry * 0.2f), rx * 0.35f, ry * 0.25f, Color{58, 72, 92, static_cast<unsigned char>(d.alpha / 2)});
            } else if (d.kind == FloorDecalKind::CRACK) {
                float len = 14.0f * d.scale;
                Color cCol{8, 7, 12, d.alpha};
                DrawLineEx({center.x - len, center.y - len * 0.4f}, {center.x - len * 0.1f, center.y + len * 0.2f}, 2.0f, cCol);
                DrawLineEx({center.x - len * 0.1f, center.y + len * 0.2f}, {center.x + len * 0.8f, center.y - len * 0.2f}, 1.8f, cCol);
                DrawLineEx({center.x - len * 0.1f, center.y + len * 0.2f}, {center.x + len * 0.3f, center.y + len * 0.8f}, 1.5f, cCol);
            }
        }

        for (const auto& w : decor.cobwebs) {
            if (w.row < startRow || w.row > endRow || w.col < startCol || w.col > endCol) continue;
            float sz = TILE_SIZE * 0.62f;
            float wx = w.col * TILE_SIZE;
            float wy = w.row * TILE_SIZE;
            float sw = static_cast<float>(textures.cobweb.width);
            float sh = static_cast<float>(textures.cobweb.height);
            Rectangle src{0, 0, sw, sh};
            Rectangle dst{wx, wy, sz, sz};
            if (w.corner == 1) { src.width = -sw; dst.x = wx + TILE_SIZE - sz; }
            else if (w.corner == 2) { src.width = -sw; src.height = -sh; dst.x = wx + TILE_SIZE - sz; dst.y = wy + TILE_SIZE - sz; }
            else if (w.corner == 3) { src.height = -sh; dst.y = wy + TILE_SIZE - sz; }
            DrawTexturePro(textures.cobweb, src, dst, {0, 0}, 0.0f, Color{190, 195, 205, 145});
        }

        // 1c. Hanging wall chains & animated flickering wall torches with warm light pools.
        for (const auto& ch : decor.chains) {
            if (ch.row < startRow || ch.row > endRow || ch.col < startCol || ch.col > endCol) continue;
            drawTile(textures.chains, ch.row, ch.col, Color{195, 190, 200, 215}, 0.78f);
        }

        for (const auto& t : decor.torches) {
            if (t.row < startRow - 2 || t.row > endRow + 2 || t.col < startCol - 2 || t.col > endCol + 2) continue;
            float flick = 0.90f + 0.10f * std::sin(timeSec * 12.0f + t.phase) + 0.05f * std::cos(timeSec * 21.0f + t.phase * 1.7f);
            Vector2 wallCenter = cellCenter({t.row, t.col});
            Vector2 lightPos{wallCenter.x, wallCenter.y + TILE_SIZE * 0.45f};

            // Warm flickering firelight pool spilling onto the corridor floor below.
            drawCircleGradientCompat(
                lightPos,
                TILE_SIZE * 1.85f * flick,
                Color{255, 145, 48, static_cast<unsigned char>(58 * flick)},
                BLANK
            );

            int frame = static_cast<int>(timeSec * 9.0f + t.phase) % 4;
            float fw = static_cast<float>(textures.torchSheet.width) / 4.0f;
            float fh = static_cast<float>(textures.torchSheet.height);
            Rectangle src{frame * fw, 0.0f, fw, fh};
            float drawSz = TILE_SIZE * 0.80f;
            Rectangle dst{
                wallCenter.x - drawSz * 0.5f,
                wallCenter.y - drawSz * 0.45f,
                drawSz,
                drawSz
            };
            DrawTexturePro(textures.torchSheet, src, dst, {0, 0}, 0.0f, WHITE);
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

            // Monster BFS Search Ring (centered on player — tightens each level!).
            DrawCircleLines(
                static_cast<int>(player.pos.x),
                static_cast<int>(player.pos.y),
                levelCfg.searchMaxRadiusTiles * TILE_SIZE,
                Color{180, 125, 255, 175}
            );
            DrawCircleLines(
                static_cast<int>(player.pos.x),
                static_cast<int>(player.pos.y),
                levelCfg.searchMinRadiusTiles * TILE_SIZE,
                Color{180, 125, 255, 95}
            );

            // Monster Directional Forward Vision Cone (130 deg) + Close-Sense / Sprint-Hearing Rings.
            {
                Vector2 mPos = monster.getPos();
                float centerAngleRad = 0.0f;
                switch (monster.getFacing()) {
                    case MonsterFacing::RIGHT: centerAngleRad = 0.0f; break;
                    case MonsterFacing::DOWN:  centerAngleRad = 1.5707963f; break;
                    case MonsterFacing::LEFT:  centerAngleRad = 3.1415926f; break;
                    case MonsterFacing::UP:    centerAngleRad = -1.5707963f; break;
                }
                float halfRad = levelCfg.visionHalfAngleDeg * (3.14159265f / 180.0f);
                float coneR = levelCfg.losRangeTiles * TILE_SIZE;
                constexpr int CONE_SEGS = 20;
                Color coneFill = monsterHasLos ? Color{255, 70, 75, 42} : Color{255, 200, 75, 34};
                Color coneEdge = monsterHasLos ? Color{255, 85, 90, 200} : Color{255, 200, 75, 165};

                Vector2 prevPt{
                    mPos.x + std::cos(centerAngleRad - halfRad) * coneR,
                    mPos.y + std::sin(centerAngleRad - halfRad) * coneR
                };
                DrawLineEx(mPos, prevPt, 2.0f, coneEdge);
                for (int i = 1; i <= CONE_SEGS; ++i) {
                    float a = (centerAngleRad - halfRad) + (2.0f * halfRad) * (static_cast<float>(i) / CONE_SEGS);
                    Vector2 curPt{mPos.x + std::cos(a) * coneR, mPos.y + std::sin(a) * coneR};
                    // Counter-clockwise winding for raylib DrawTriangle
                    DrawTriangle(mPos, curPt, prevPt, coneFill);
                    DrawLineEx(prevPt, curPt, 2.0f, coneEdge);
                    prevPt = curPt;
                }
                DrawLineEx(mPos, prevPt, 2.0f, coneEdge);

                // Behind/beside close-sense ring (walk vs expanded sprint hearing ring).
                DrawCircleLines(
                    static_cast<int>(mPos.x),
                    static_cast<int>(mPos.y),
                    levelCfg.closeSenseWalkTiles * TILE_SIZE,
                    Color{255, 155, 75, 150}
                );
                DrawCircleLines(
                    static_cast<int>(mPos.x),
                    static_cast<int>(mPos.y),
                    levelCfg.closeSenseSprintTiles * TILE_SIZE,
                    player.sprinting ? Color{255, 95, 55, 210} : Color{255, 115, 65, 80}
                );

                // Chase-break radius.
                DrawCircleLines(
                    static_cast<int>(mPos.x),
                    static_cast<int>(mPos.y),
                    levelCfg.chaseBreakRadiusTiles * TILE_SIZE,
                    monster.getState() == MonsterState::CHASE ? Color{255, 70, 80, 210} : Color{255, 85, 90, 95}
                );
            }

            // Monster LOS ray.
            DrawLineEx(
                monster.getPos(),
                player.pos,
                2.5f,
                monsterHasLos ? Color{255, 70, 70, 220} : Color{150, 150, 170, 95}
            );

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

        // 7. Spread-out Graphical Horror HUD / Debug Sidebar.
        if (phase != GamePhase::JUMPSCARE) {
            if (!debugMode) {
                float hudScale = std::min(uiScale, std::max(0.65f, static_cast<float>(viewW) / 1180.0f));
                float pad = 18.0f * hudScale;
                float innerPad = 12.0f * hudScale;

                // --- (A) TOP-LEFT: Level Badge + Graphical Chest Icons + Graphical Exit Lock Icon ---
                {
                    int lvlFont = static_cast<int>(std::round(20.0f * hudScale));
                    const char* lvlStr = TextFormat("LVL %d/%d", currentLevel, MAX_LEVELS);
                    int lvlW = MeasureText(lvlStr, lvlFont);

                    float iconSz = 30.0f * hudScale;
                    float iconGap = 6.0f * hudScale;
                    int totalChests = maze.getTotalChests();
                    float chestsW = (totalChests > 0)
                        ? (totalChests * iconSz + (totalChests - 1) * iconGap)
                        : 0.0f;
                    float dividerGap = 14.0f * hudScale;
                    float lockAreaW = 36.0f * hudScale;

                    float boxW = innerPad * 2 + lvlW + dividerGap + (totalChests > 0 ? chestsW + dividerGap : 0.0f) + lockAreaW;
                    float boxH = std::max(static_cast<float>(lvlFont), iconSz) + innerPad * 2;
                    Rectangle topLeft{pad, pad, boxW, boxH};

                    DrawRectangleRounded(topLeft, 0.22f, 6, Color{10, 8, 16, 205});
                    drawRoundedLinesCompat(
                        topLeft, 0.22f, 6, std::max(1.2f, 1.4f * hudScale),
                        exitUnlocked ? Color{70, 190, 155, 235} : Color{115, 42, 48, 225}
                    );

                    float curX = topLeft.x + innerPad;
                    float midY = topLeft.y + topLeft.height * 0.5f;

                    DrawText(lvlStr, static_cast<int>(curX), static_cast<int>(midY - lvlFont * 0.5f), lvlFont, Color{240, 125, 120, 255});
                    curX += lvlW + dividerGap * 0.5f;

                    // Vertical separator.
                    DrawLineEx({curX, topLeft.y + 8 * hudScale}, {curX, topLeft.y + boxH - 8 * hudScale}, std::max(1.0f, hudScale), Color{75, 50, 62, 190});
                    curX += dividerGap * 0.5f;

                    // Graphical Chest slots (bright gold-lit when collected, dimmed silhouette when remaining).
                    if (totalChests > 0) {
                        for (int i = 0; i < totalChests; ++i) {
                            bool collected = (i < keysCollected);
                            Rectangle slot{curX, midY - iconSz * 0.5f, iconSz, iconSz};
                            DrawRectangleRounded(slot, 0.2f, 4, collected ? Color{52, 40, 22, 230} : Color{22, 18, 30, 210});
                            drawRoundedLinesCompat(
                                slot, 0.2f, 4, std::max(1.0f, hudScale),
                                collected ? Color{245, 200, 95, 240} : Color{72, 58, 76, 175}
                            );
                            Rectangle src{0, 0, static_cast<float>(textures.chest.width), static_cast<float>(textures.chest.height)};
                            float p = 3.0f * hudScale;
                            Rectangle dst{slot.x + p, slot.y + p, slot.width - p * 2, slot.height - p * 2};
                            DrawTexturePro(
                                textures.chest, src, dst, {0, 0}, 0.0f,
                                collected ? WHITE : Color{115, 100, 110, 105}
                            );
                            curX += iconSz + iconGap;
                        }
                        curX += (dividerGap - iconGap) * 0.5f;
                        DrawLineEx({curX, topLeft.y + 8 * hudScale}, {curX, topLeft.y + boxH - 8 * hudScale}, std::max(1.0f, hudScale), Color{75, 50, 62, 190});
                        curX += dividerGap * 0.5f;
                    }

                    // Graphical Padlock / Open Gate icon for Exit status.
                    float lockCx = curX + lockAreaW * 0.5f;
                    float lockCy = midY + 3.0f * hudScale;
                    float bodyW = 18.0f * hudScale;
                    float bodyH = 14.0f * hudScale;
                    float shackleR = 6.5f * hudScale;
                    if (exitUnlocked) {
                        // Glowing open shackle (shifted up & tilted right).
                        Color openCol{110, 245, 200, 255};
                        DrawCircleLines(static_cast<int>(lockCx + 5.0f * hudScale), static_cast<int>(lockCy - bodyH * 0.65f), shackleR, openCol);
                        DrawRectangleRounded(Rectangle{lockCx - bodyW * 0.5f, lockCy - bodyH * 0.45f, bodyW, bodyH}, 0.25f, 4, Color{35, 145, 120, 255});
                        drawRoundedLinesCompat(Rectangle{lockCx - bodyW * 0.5f, lockCy - bodyH * 0.45f, bodyW, bodyH}, 0.25f, 4, std::max(1.0f, hudScale), openCol);
                        DrawCircle(static_cast<int>(lockCx), static_cast<int>(lockCy + 1.0f * hudScale), 2.5f * hudScale, Color{15, 35, 32, 255});
                    } else {
                        // Sealed crimson padlock.
                        Color lockCol{225, 85, 90, 255};
                        DrawCircleLines(static_cast<int>(lockCx), static_cast<int>(lockCy - bodyH * 0.45f), shackleR, lockCol);
                        DrawRectangleRounded(Rectangle{lockCx - bodyW * 0.5f, lockCy - bodyH * 0.45f, bodyW, bodyH}, 0.25f, 4, Color{130, 32, 40, 255});
                        drawRoundedLinesCompat(Rectangle{lockCx - bodyW * 0.5f, lockCy - bodyH * 0.45f, bodyW, bodyH}, 0.25f, 4, std::max(1.0f, hudScale), lockCol);
                        DrawCircle(static_cast<int>(lockCx), static_cast<int>(lockCy + 1.0f * hudScale), 2.5f * hudScale, Color{25, 10, 14, 255});
                    }
                }

                // --- (B) TOP-RIGHT: Graphical Clock Icon + Countdown Timer + Clickable [||] Pause Button ---
                {
                    int totalSec = std::max(0, static_cast<int>(std::ceil(timeRemaining)));
                    const char* timerStr = TextFormat("%02d:%02d", totalSec / 60, totalSec % 60);
                    int timerFont = static_cast<int>(std::round(26.0f * hudScale));
                    int tw = MeasureText(timerStr, timerFont);

                    float clockR = 12.0f * hudScale;
                    float clockGap = 10.0f * hudScale;
                    float barH = 5.0f * hudScale;
                    float boxW = innerPad * 2 + clockR * 2 + clockGap + tw;
                    float boxH = innerPad * 2 + timerFont + 6.0f * hudScale + barH;

                    // Clickable [||] Pause Button positioned cleanly at the far top-right.
                    float pauseBtnSz = boxH;
                    float pauseGap = 10.0f * hudScale;
                    Rectangle pauseBtn{static_cast<float>(viewW) - pauseBtnSz - pad, pad, pauseBtnSz, pauseBtnSz};
                    bool hoverPause = !paused && CheckCollisionPointRec(mousePos, pauseBtn);
                    DrawRectangleRounded(pauseBtn, 0.22f, 6, hoverPause ? Color{36, 36, 46, 235} : Color{10, 8, 16, 208});
                    drawRoundedLinesCompat(pauseBtn, 0.22f, 6, std::max(1.2f, 1.4f * hudScale), hoverPause ? WHITE : Color{95, 95, 110, 210});
                    float pBarW = 5.0f * hudScale;
                    float pBarH = 20.0f * hudScale;
                    float pCx = pauseBtn.x + pauseBtn.width * 0.5f;
                    float pCy = pauseBtn.y + pauseBtn.height * 0.5f;
                    DrawRectangleRounded({pCx - pBarW * 1.5f, pCy - pBarH * 0.5f, pBarW, pBarH}, 0.3f, 3, hoverPause ? WHITE : Color{225, 225, 235, 240});
                    DrawRectangleRounded({pCx + pBarW * 0.5f, pCy - pBarH * 0.5f, pBarW, pBarH}, 0.3f, 3, hoverPause ? WHITE : Color{225, 225, 235, 240});
                    if (hoverPause && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && phase == GamePhase::PLAYING) {
                        paused = true;
                        pauseSelected = 0;
                        PauseMusicStream(audio.ambience);
                        StopSound(audio.lureActive);
                    }

                    Rectangle topRight{pauseBtn.x - boxW - pauseGap, pad, boxW, boxH};

                    bool lowTime = (timeRemaining <= 15.0f);
                    float tPulse = lowTime ? (0.65f + 0.35f * std::sin(timeSec * 10.0f)) : 1.0f;
                    Color accent = lowTime
                        ? Color{static_cast<unsigned char>(255 * tPulse), 75, 80, 255}
                        : Color{235, 215, 185, 255};

                    DrawRectangleRounded(topRight, 0.22f, 6, Color{10, 8, 16, 208});
                    drawRoundedLinesCompat(topRight, 0.22f, 6, std::max(1.2f, 1.4f * hudScale), lowTime ? Color{235, 65, 70, 240} : Color{110, 46, 52, 225});

                    // Graphical clock icon with moving hand.
                    float cx = topRight.x + innerPad + clockR;
                    float cy = topRight.y + innerPad + timerFont * 0.5f;
                    DrawCircle(static_cast<int>(cx), static_cast<int>(cy), clockR, Color{22, 18, 30, 240});
                    DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), clockR, accent);
                    float handAngle = -1.5708f + (1.0f - std::clamp(timeRemaining / std::max(1.0f, levelCfg.timeLimitSec), 0.0f, 1.0f)) * 6.28318f;
                    DrawLineEx({cx, cy}, {cx, cy - clockR * 0.58f}, std::max(1.5f, 1.6f * hudScale), accent);
                    DrawLineEx({cx, cy}, {cx + std::cos(handAngle) * clockR * 0.72f, cy + std::sin(handAngle) * clockR * 0.72f}, std::max(1.5f, 1.6f * hudScale), lowTime ? Color{255, 80, 80, 255} : Color{235, 180, 95, 255});

                    DrawText(timerStr, static_cast<int>(topRight.x + innerPad + clockR * 2 + clockGap), static_cast<int>(topRight.y + innerPad), timerFont, accent);

                    // Thin timer bar underneath.
                    float timeFrac = std::clamp(timeRemaining / std::max(1.0f, levelCfg.timeLimitSec), 0.0f, 1.0f);
                    Rectangle tBarBg{topRight.x + innerPad, topRight.y + innerPad + timerFont + 5.0f * hudScale, boxW - innerPad * 2, barH};
                    DrawRectangleRounded(tBarBg, 0.5f, 4, Color{28, 22, 36, 240});
                    if (timeFrac > 0.001f) {
                        DrawRectangleRounded(Rectangle{tBarBg.x, tBarBg.y, tBarBg.width * timeFrac, tBarBg.height}, 0.5f, 4, lowTime ? Color{235, 65, 70, 255} : Color{210, 165, 95, 255});
                    }
                }

                // --- (C) BOTTOM-LEFT: Dedicated Graphical Stamina Gauge ---
                {
                    float staminaFrac = std::clamp(player.stamina / MAX_STAMINA, 0.0f, 1.0f);
                    bool lowOrExhausted = player.exhausted || staminaFrac < 0.28f;
                    float warnPulse = 0.70f + 0.30f * std::sin(timeSec * 9.0f);

                    float boxW = 240.0f * hudScale;
                    float boxH = 44.0f * hudScale;
                    Rectangle stamBox{pad, static_cast<float>(viewH) - boxH - pad, boxW, boxH};

                    DrawRectangleRounded(stamBox, 0.25f, 6, Color{10, 8, 16, 205});
                    drawRoundedLinesCompat(
                        stamBox, 0.25f, 6, std::max(1.2f, 1.4f * hudScale),
                        lowOrExhausted ? Color{220, 65, 70, 235} : Color{95, 75, 85, 215}
                    );

                    // Graphical lightning-bolt stamina icon.
                    float ix = stamBox.x + 20.0f * hudScale;
                    float iy = stamBox.y + boxH * 0.5f;
                    Color boltCol = lowOrExhausted
                        ? Color{static_cast<unsigned char>(240 * warnPulse), 70, 75, 255}
                        : (player.sprinting ? Color{255, 225, 120, 255} : Color{220, 175, 95, 255});
                    DrawTriangle(
                        {ix + 3.0f * hudScale, iy - 11.0f * hudScale},
                        {ix - 6.0f * hudScale, iy + 1.0f * hudScale},
                        {ix + 1.0f * hudScale, iy + 1.0f * hudScale},
                        boltCol
                    );
                    DrawTriangle(
                        {ix - 1.0f * hudScale, iy - 1.0f * hudScale},
                        {ix - 3.0f * hudScale, iy + 11.0f * hudScale},
                        {ix + 6.0f * hudScale, iy - 1.0f * hudScale},
                        boltCol
                    );

                    // Stamina bar fill.
                    float barX = stamBox.x + 38.0f * hudScale;
                    float barW = boxW - 50.0f * hudScale;
                    float barH = 14.0f * hudScale;
                    Rectangle barBg{barX, iy - barH * 0.5f, barW, barH};
                    DrawRectangleRounded(barBg, 0.4f, 4, Color{26, 22, 36, 245});
                    if (staminaFrac > 0.001f) {
                        Color fillCol = lowOrExhausted
                            ? Color{220, 65, 70, 255}
                            : (player.sprinting ? Color{250, 205, 110, 255} : Color{205, 160, 88, 255});
                        DrawRectangleRounded(Rectangle{barBg.x, barBg.y, barBg.width * staminaFrac, barBg.height}, 0.4f, 4, fillCol);
                    }
                    if (player.exhausted) {
                        float threshX = barBg.x + barBg.width * (EXHAUSTION_RECOVERY / MAX_STAMINA);
                        DrawLineEx({threshX, barBg.y - 2.0f * hudScale}, {threshX, barBg.y + barBg.height + 2.0f * hudScale}, std::max(1.5f, 1.8f * hudScale), Color{255, 230, 230, 225});
                    }
                    drawRoundedLinesCompat(barBg, 0.4f, 4, std::max(1.0f, hudScale), Color{105, 86, 96, 215});
                }

                // --- (D) BOTTOM-CENTER: Prominent Graphical LURE Bell Belt ---
                {
                    int totalLures = levelCfg.lureCount;
                    float slotSz = 48.0f * hudScale;
                    float slotGap = 8.0f * hudScale;
                    float slotsW = totalLures * slotSz + std::max(0, totalLures - 1) * slotGap;

                    int keyFont = static_cast<int>(std::round(13.0f * hudScale));
                    int countFont = static_cast<int>(std::round(24.0f * hudScale));
                    const char* spaceLbl = "SPACE";
                    const char* countLbl = TextFormat("x%d", luresRemaining);
                    float keyCapW = static_cast<float>(MeasureText(spaceLbl, keyFont)) + 16.0f * hudScale;
                    float keyCapH = 24.0f * hudScale;
                    float countW = static_cast<float>(MeasureText(countLbl, countFont)) + 8.0f * hudScale;

                    float activeBarH = activeLure.active ? (7.0f * hudScale) : 0.0f;
                    float activeGap  = activeLure.active ? (7.0f * hudScale) : 0.0f;
                    float beltPadX = 14.0f * hudScale;
                    float beltPadY = 10.0f * hudScale;

                    float beltW = beltPadX * 2 + keyCapW + 12.0f * hudScale + slotsW + 12.0f * hudScale + countW;
                    float beltH = beltPadY * 2 + slotSz + activeGap + activeBarH;
                    Rectangle belt{
                        (static_cast<float>(viewW) - beltW) * 0.5f,
                        static_cast<float>(viewH) - beltH - pad,
                        beltW,
                        beltH
                    };

                    Color beltBorder = activeLure.active
                        ? Color{120, 230, 245, 245}
                        : (luresRemaining == 0 ? Color{140, 48, 52, 220} : Color{165, 130, 75, 230});

                    DrawRectangleRounded(belt, 0.22f, 6, Color{10, 8, 16, 222});
                    drawRoundedLinesCompat(belt, 0.22f, 6, std::max(1.5f, 1.8f * hudScale), beltBorder);

                    float slotRowY = belt.y + beltPadY;
                    float slotMidY = slotRowY + slotSz * 0.5f;

                    // [SPACE] tactile keycap badge.
                    Rectangle keyCap{belt.x + beltPadX, slotMidY - keyCapH * 0.5f, keyCapW, keyCapH};
                    DrawRectangleRounded(keyCap, 0.28f, 4, activeLure.active ? Color{28, 72, 85, 245} : Color{32, 26, 44, 245});
                    drawRoundedLinesCompat(keyCap, 0.28f, 4, std::max(1.0f, hudScale), activeLure.active ? Color{135, 235, 250, 245} : Color{145, 125, 155, 220});
                    int swTxt = MeasureText(spaceLbl, keyFont);
                    DrawText(
                        spaceLbl,
                        static_cast<int>(keyCap.x + (keyCap.width - swTxt) * 0.5f),
                        static_cast<int>(keyCap.y + (keyCap.height - keyFont) * 0.5f),
                        keyFont,
                        activeLure.active ? Color{170, 248, 255, 255} : Color{230, 220, 200, 255}
                    );

                    // Individual Graphical Lure Bell Slots!
                    float curX = keyCap.x + keyCap.width + 12.0f * hudScale;
                    Rectangle lureSrc{0, 0, static_cast<float>(textures.lure.width), static_cast<float>(textures.lure.height)};
                    for (int i = 0; i < totalLures; ++i) {
                        bool available = (i < luresRemaining);
                        bool isActiveRingSlot = activeLure.active && (i == luresRemaining);
                        Rectangle slot{curX, slotRowY, slotSz, slotSz};

                        Color slotBg = isActiveRingSlot
                            ? Color{24, 65, 76, 240}
                            : (available ? Color{36, 28, 20, 235} : Color{18, 15, 24, 195});
                        Color slotBdr = isActiveRingSlot
                            ? Color{130, 240, 255, 255}
                            : (available ? Color{225, 178, 92, 235} : Color{60, 52, 68, 150});

                        DrawRectangleRounded(slot, 0.22f, 4, slotBg);
                        drawRoundedLinesCompat(slot, 0.22f, 4, std::max(1.2f, 1.3f * hudScale), slotBdr);

                        float p = 5.0f * hudScale;
                        float wobble = isActiveRingSlot ? (std::sin(timeSec * 28.0f) * 9.0f) : 0.0f;
                        Rectangle dst{slot.x + slot.width * 0.5f, slot.y + slot.height * 0.5f, slot.width - p * 2, slot.height - p * 2};
                        Color bellTint = isActiveRingSlot
                            ? Color{185, 250, 255, 255}
                            : (available ? WHITE : Color{90, 82, 98, 55});
                        DrawTexturePro(textures.lure, lureSrc, dst, {dst.width * 0.5f, dst.height * 0.5f}, wobble, bellTint);

                        curX += slotSz + slotGap;
                    }

                    // Large, prominent xN counter on the right side of the belt.
                    float countX = curX - slotGap + 12.0f * hudScale;
                    Color countCol = (luresRemaining == 0)
                        ? Color{215, 75, 80, 255}
                        : (activeLure.active ? Color{140, 240, 255, 255} : Color{245, 205, 120, 255});
                    DrawText(countLbl, static_cast<int>(countX), static_cast<int>(slotMidY - countFont * 0.5f), countFont, countCol);

                    // 5.0s Active Decoy Countdown Bar across the bottom of the belt.
                    if (activeLure.active) {
                        float lureFrac = std::clamp(activeLure.timer / activeLure.duration, 0.0f, 1.0f);
                        Rectangle lBarBg{belt.x + beltPadX, slotRowY + slotSz + activeGap, beltW - beltPadX * 2, activeBarH};
                        DrawRectangleRounded(lBarBg, 0.5f, 4, Color{18, 34, 42, 240});
                        DrawRectangleRounded(Rectangle{lBarBg.x, lBarBg.y, lBarBg.width * lureFrac, lBarBg.height}, 0.5f, 4, Color{125, 235, 250, 255});
                    }
                }

                // --- (E) BOTTOM-RIGHT: Compact Quiet Controls & Audio Indicator ---
                {
                    int hintFont = static_cast<int>(std::round(13.0f * hudScale));
                    const char* miniHint = audio.muted
                        ? "Shift: Run  |  ESC: Pause  |  M: Unmute  |  Ctrl+D: Debug"
                        : "Shift: Run  |  ESC: Pause  |  M: Mute  |  Ctrl+D: Debug";
                    int hw = MeasureText(miniHint, hintFont);
                    float boxW = hw + innerPad * 2;
                    float boxH = hintFont + 16.0f * hudScale;
                    Rectangle brBox{
                        static_cast<float>(viewW) - boxW - pad,
                        static_cast<float>(viewH) - boxH - pad,
                        boxW,
                        boxH
                    };
                    DrawRectangleRounded(brBox, 0.25f, 6, Color{10, 8, 16, 170});
                    drawRoundedLinesCompat(brBox, 0.25f, 6, std::max(1.0f, hudScale * 0.9f), Color{75, 58, 72, 160});
                    DrawText(
                        miniHint,
                        static_cast<int>(brBox.x + innerPad),
                        static_cast<int>(brBox.y + (boxH - hintFont) * 0.5f),
                        hintFont,
                        Color{175, 170, 190, 220}
                    );
                }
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

                // Direct Jump-to-Level 1..10 Grid (also bound to keys 1-9 & 0).
                DrawText("Jump to Level (Keys 1-9, 0=10):", static_cast<int>(innerX), static_cast<int>(gridTopY - 18.0f * uiScale), smallFont, Color{205, 195, 215, 255});
                for (int lvl = 1; lvl <= MAX_LEVELS; ++lvl) {
                    int row = (lvl - 1) / 5;
                    int col = (lvl - 1) % 5;
                    Rectangle b{
                        innerX + col * (lvlBtnW + cellGap),
                        gridTopY + row * (lvlBtnH + cellGap),
                        lvlBtnW,
                        lvlBtnH
                    };
                    bool isCur = (lvl == currentLevel);
                    Color nBg = isCur ? Color{155, 48, 56, 255} : Color{38, 32, 50, 255};
                    Color hBg = isCur ? Color{175, 58, 66, 255} : Color{68, 54, 86, 255};
                    Color pBg = Color{195, 68, 76, 255};
                    Color bdr = isCur ? Color{245, 195, 125, 255} : Color{100, 84, 120, 215};
                    if (drawButton(b, TextFormat("%d", lvl), smallFont, uiScale, mousePos, nBg, hBg, pBg, bdr, isCur ? Color{255, 240, 200, 255} : Color{215, 210, 225, 255})) {
                        loadLevel(lvl);
                    }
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

                float lastBtnBottom = timerBtn.y + timerBtn.height;
                if (callbacks.onChestChallenge || callbacks.onPenaltyChallenge) {
                    if (callbacks.onChestChallenge && drawButton(testRhythmBtn, "Test Rhythm", smallFont, uiScale, mousePos,
                               Color{75, 28, 55, 255}, Color{110, 40, 80, 255}, Color{135, 50, 98, 255}, Color{200, 110, 165, 230})) {
                        PauseMusicStream(audio.ambience);
                        StopSound(audio.lureActive);
                        callbacks.onChestChallenge(currentLevel, &externalWindowClosed);
                        ResumeMusicStream(audio.ambience);
                    }
                    if (callbacks.onPenaltyChallenge && drawButton(testPenaltyBtn, "Test Penalty", smallFont, uiScale, mousePos,
                               Color{78, 35, 28, 255}, Color{115, 50, 38, 255}, Color{140, 62, 48, 255}, Color{215, 125, 95, 230})) {
                        PauseMusicStream(audio.ambience);
                        StopSound(audio.lureActive);
                        callbacks.onPenaltyChallenge(currentLevel, &externalWindowClosed);
                        ResumeMusicStream(audio.ambience);
                    }
                    lastBtnBottom = testRhythmBtn.y + testRhythmBtn.height;
                }

                // Telemetry readout.
                float infoY = lastBtnBottom + 18.0f * uiScale;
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
                DrawText(TextFormat("BFS Ring: %.0f-%.0ft | Hear: %.1f/%.1ft", levelCfg.searchMinRadiusTiles, levelCfg.searchMaxRadiusTiles, levelCfg.closeSenseWalkTiles, levelCfg.closeSenseSprintTiles), static_cast<int>(innerX), static_cast<int>(infoY + step * 3), smallFont, Color{195, 150, 255, 255});
                DrawText(TextFormat("Lures: %d%s  |  Stam: %.0f%%", luresRemaining, activeLure.active ? TextFormat("(%.1fs)", activeLure.timer) : "", player.stamina), static_cast<int>(innerX), static_cast<int>(infoY + step * 4), smallFont, Color{140, 230, 245, 255});
                DrawText(TextFormat("Grid: %dx%d  (Loops: %d)", maze.getRows(), maze.getCols(), maze.getLoopsAdded()), static_cast<int>(innerX), static_cast<int>(infoY + step * 5), smallFont, Color{195, 190, 210, 255});
                DrawText(TextFormat("Player: (%d,%d)  Exit: (%d,%d)", pRow, pCol, maze.getExit().row, maze.getExit().col), static_cast<int>(innerX), static_cast<int>(infoY + step * 6), smallFont, Color{110, 245, 140, 255});
                DrawText(TextFormat("Keys: %d/%d  (%s)", keysCollected, maze.getTotalChests(), exitUnlocked ? "OPEN" : "LOCKED"), static_cast<int>(innerX), static_cast<int>(infoY + step * 7), smallFont, exitUnlocked ? Color{100, 255, 195, 255} : Color{255, 195, 95, 255});
            }

            // Top-Center Atmospheric Lore / Status Banner (clear of the bottom lure belt!).
            if (bannerTimer > 0.0f && !bannerText.empty() && phase == GamePhase::PLAYING) {
                float fade = std::min(1.0f, bannerTimer / 0.7f);
                int fontSize = static_cast<int>(std::round(16.0f * uiScale));
                int textW = MeasureText(bannerText.c_str(), fontSize);
                int padX = static_cast<int>(std::round(20.0f * uiScale));
                int padY = static_cast<int>(std::round(10.0f * uiScale));
                int bw = textW + padX * 2;
                int bh = fontSize + padY * 2;
                int centerX = debugMode ? static_cast<int>(debugPanel.x * 0.5f) : viewW / 2;
                int bx = std::max(12, centerX - bw / 2);
                int by = debugMode
                    ? (viewH - bh - static_cast<int>(std::round(22.0f * uiScale)))
                    : static_cast<int>(std::round(82.0f * uiScale));

                Color bg{10, 8, 16, static_cast<unsigned char>(215 * fade)};
                Color border{bannerColor.r, bannerColor.g, bannerColor.b, static_cast<unsigned char>(210 * fade)};
                Color fg{bannerColor.r, bannerColor.g, bannerColor.b, static_cast<unsigned char>(255 * fade)};

                Rectangle bRec{static_cast<float>(bx), static_cast<float>(by), static_cast<float>(bw), static_cast<float>(bh)};
                DrawRectangleRounded(bRec, 0.25f, 6, bg);
                drawRoundedLinesCompat(bRec, 0.25f, 6, std::max(1.0f, uiScale), border);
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

        // 9. Clean Minimalist In-Game PAUSE & EXIT Overlay.
        if (paused && phase == GamePhase::PLAYING) {
            DrawRectangle(0, 0, viewW, viewH, Color{0, 0, 0, 218});

            bool hasTut = static_cast<bool>(callbacks.onOpenTutorial);
            std::vector<const char*> items;
            items.push_back("RESUME");
            if (hasTut) items.push_back("TUTORIAL");
            items.push_back("RESTART LEVEL");
            items.push_back("MAIN MENU");
            items.push_back("EXIT GAME");
            int count = static_cast<int>(items.size());

            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
                pauseSelected = (pauseSelected + count - 1) % count;
            }
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
                pauseSelected = (pauseSelected + 1) % count;
            }

            float pTitleSize = 58.0f * uiScale;
            Vector2 tMeas = MeasureTextEx(pauseSerif.font, "PAUSED", pTitleSize, 3.0f);
            float pTitleY = viewH * 0.20f;
            DrawTextEx(pauseSerif.font, "PAUSED", {(viewW - tMeas.x) * 0.5f, pTitleY}, pTitleSize, 3.0f, WHITE);

            float lineW = 140.0f * uiScale;
            DrawLineEx({(viewW - lineW) * 0.5f, pTitleY + tMeas.y + 12.0f * uiScale},
                       {(viewW + lineW) * 0.5f, pTitleY + tMeas.y + 12.0f * uiScale},
                       1.5f * uiScale, Color{110, 110, 120, 180});

            float itemFont = 26.0f * uiScale;
            float itemH = 54.0f * uiScale;
            float itemW = 320.0f * uiScale;
            float startY = pTitleY + tMeas.y + 48.0f * uiScale;

            int activated = -1;
            for (int i = 0; i < count; ++i) {
                Rectangle rec{(viewW - itemW) * 0.5f, startY + i * itemH, itemW, itemH - 6.0f * uiScale};
                bool hov = CheckCollisionPointRec(mousePos, rec);
                if (hov) pauseSelected = i;
                bool sel = (pauseSelected == i);

                Color fg = sel ? WHITE : Color{145, 145, 155, 255};
                Vector2 m = MeasureTextEx(pauseSans.font, items[i], itemFont, 1.8f);
                float tx = (viewW - m.x) * 0.5f;
                float ty = rec.y + (rec.height - m.y) * 0.5f;
                DrawTextEx(pauseSans.font, items[i], {tx, ty}, itemFont, 1.8f, fg);
                if (sel) {
                    DrawLineEx({tx - 10.0f * uiScale, ty + m.y + 4.0f * uiScale},
                               {tx + m.x + 10.0f * uiScale, ty + m.y + 4.0f * uiScale},
                               1.6f * uiScale, WHITE);
                    DrawCircle(static_cast<int>(tx - 20.0f * uiScale), static_cast<int>(ty + m.y * 0.5f), 4.0f * uiScale, Color{165, 18, 24, 255});
                }

                if ((hov && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || (sel && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)))) {
                    activated = i;
                }
            }

            if (activated >= 0) {
                std::string choice = items[activated];
                if (choice == "RESUME") {
                    paused = false;
                    ResumeMusicStream(audio.ambience);
                } else if (choice == "TUTORIAL" && callbacks.onOpenTutorial) {
                    if (!callbacks.onOpenTutorial()) {
                        externalWindowClosed = true;
                    }
                } else if (choice == "RESTART LEVEL") {
                    paused = false;
                    ResumeMusicStream(audio.ambience);
                    loadLevel(currentLevel);
                } else if (choice == "MAIN MENU") {
                    paused = false;
                    returnToMenu = true;
                } else if (choice == "EXIT GAME") {
                    paused = false;
                    exitGameRequested = true;
                }
            }
        }

        // 10. End-of-Level / Game Over / Final Victory Overlays.
        if (phase == GamePhase::GAME_OVER) {
            DrawRectangle(0, 0, viewW, viewH, Color{8, 2, 4, 215});
            const char* title = timeExpired ? "TIME EXPIRED - CLAIMED BY THE DARK" : "CAPTURED BY THE STALKER";
            const char* sub1 = TextFormat("Level %d / %d  |  Keys Recovered: %d / %d", currentLevel, MAX_LEVELS, keysCollected, maze.getTotalChests());
            const char* sub2 = TextFormat("ENTER / R: Retry Level %d   |   ESC: Main Menu", currentLevel);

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
    UnloadTexture(textures.torchSheet);
    UnloadTexture(textures.bloodStain);
    UnloadTexture(textures.bones);
    UnloadTexture(textures.cobweb);
    UnloadTexture(textures.chains);
    UnloadTexture(textures.playerSheet);
    UnloadTexture(textures.playerRunSheet);
    UnloadTexture(textures.monsterSheet);
    UnloadTexture(textures.lure);
    UnloadTexture(textures.jumpscare1);
    UnloadTexture(textures.jumpscare2);
    UnloadTexture(textures.lanternOverlay);

    for (auto& s : audio.walkSteps) UnloadSound(s);
    for (auto& s : audio.runSteps) UnloadSound(s);
    for (auto& s : audio.monsterSteps) UnloadSound(s);
    UnloadSound(audio.exhaustedSfx);
    UnloadSound(audio.wallBump);
    UnloadSound(audio.doorLocked);
    UnloadSound(audio.doorUnlock);
    UnloadSound(audio.chestOpen);
    UnloadSound(audio.exitEscape);
    UnloadSound(audio.lureActive);
    UnloadSound(audio.chaseSting);
    UnloadSound(audio.heartbeat);
    UnloadSound(audio.jumpscare);
    UnloadSound(audio.levelClear);
    UnloadSound(audio.timerTick);
    StopMusicStream(audio.ambience);
    UnloadMusicStream(audio.ambience);
    pauseSerif.unload();
    pauseSans.unload();

    if (WindowShouldClose() || externalWindowClosed) return MazeSessionExit::WINDOW_CLOSED;
    if (exitGameRequested) return MazeSessionExit::EXIT_GAME;
    return MazeSessionExit::RETURN_TO_MENU;
}
