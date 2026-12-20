#include "physics.hpp"
#include "../resources/assets.hpp"

#include <cmath>

using namespace std;

// =============================================================================
// Collision & movement
// =============================================================================

// Gently slides the player around a wall edge when they only slightly clip a corner
static void applyCornerAssist(float& perpPos, float perpHalf, int minIdx, int maxIdx,
                              bool firstBlocked, bool secondBlocked, float dt) {
    if (minIdx == maxIdx || firstBlocked == secondBlocked) return;

    float maxStep = CORNER_ASSIST_SPEED * dt;
    if (firstBlocked) {
        float overlap = (minIdx + 1) * TILE_SIZE - (perpPos - perpHalf);
        if (overlap > 0.0f && overlap <= CORNER_MAX_OVERLAP) {
            perpPos += (overlap < maxStep ? overlap : maxStep);
        }
    } else {
        float overlap = (perpPos + perpHalf) - maxIdx * TILE_SIZE;
        if (overlap > 0.0f && overlap <= CORNER_MAX_OVERLAP) {
            perpPos -= (overlap < maxStep ? overlap : maxStep);
        }
    }
}

static void resolveAxis(const Maze& maze, float& pos, float& perpPos, float half, float perpHalf,
                        float delta, bool perpMoving, bool isXAxis, bool exitUnlocked, float dt,
                        CollisionResult& out) {
    if (delta == 0.0f) return;

    float nextPos = pos + delta;
    int minPerp = (int)floorf((perpPos - perpHalf + COLLISION_EPSILON) / TILE_SIZE);
    int maxPerp = (int)floorf((perpPos + perpHalf - COLLISION_EPSILON) / TILE_SIZE);
    float leadingEdge = (delta > 0.0f) ? (nextPos + half) : (nextPos - half);
    int edgeTile = (int)floorf(leadingEdge / TILE_SIZE);

    bool blocked = false;
    for (int perp = minPerp; perp <= maxPerp; perp++) {
        int row = isXAxis ? perp : edgeTile;
        int col = isXAxis ? edgeTile : perp;
        if (!maze.isWalkable(row, col, exitUnlocked)) {
            blocked = true;
            if (maze.at(row, col) == Cell::EXIT && !exitUnlocked) {
                out.hitLockedExit = true;
            }
        }
    }

    if (blocked) {
        if (delta > 0.0f) {
            nextPos = edgeTile * TILE_SIZE - half - COLLISION_EPSILON;
        } else {
            nextPos = (edgeTile + 1) * TILE_SIZE + half + COLLISION_EPSILON;
        }
        out.hitWall = true;

        if (!perpMoving) {
            int firstRow = isXAxis ? minPerp : edgeTile;
            int firstCol = isXAxis ? edgeTile : minPerp;
            int secondRow = isXAxis ? maxPerp : edgeTile;
            int secondCol = isXAxis ? edgeTile : maxPerp;
            bool firstBlocked = !maze.isWalkable(firstRow, firstCol, exitUnlocked);
            bool secondBlocked = !maze.isWalkable(secondRow, secondCol, exitUnlocked);
            applyCornerAssist(perpPos, perpHalf, minPerp, maxPerp,
                              firstBlocked, secondBlocked, dt);
        }
    }

    pos = nextPos;
}

CollisionResult moveAndCollide(const Maze& maze, Player& player, Vector2 moveDir,
                               float activeSpeed, bool exitUnlocked, float dt) {
    CollisionResult result;
    resolveAxis(maze, player.pos.x, player.pos.y, player.halfW, player.halfH,
                moveDir.x * activeSpeed * dt, moveDir.y != 0.0f,
                true, exitUnlocked, dt, result);
    resolveAxis(maze, player.pos.y, player.pos.x, player.halfH, player.halfW,
                moveDir.y * activeSpeed * dt, moveDir.x != 0.0f,
                false, exitUnlocked, dt, result);
    return result;
}

void updatePlayerMovement(MazeGameState& state, MazeAudio& audio, bool shiftDown, float dt) {
    Player& player = state.player;
    Vector2 dir = {0.0f, 0.0f};
    if (IsKeyDown(KEY_RIGHT)) dir.x += 1.0f;
    if (IsKeyDown(KEY_LEFT)) dir.x -= 1.0f;
    if (IsKeyDown(KEY_DOWN)) dir.y += 1.0f;
    if (IsKeyDown(KEY_UP)) dir.y -= 1.0f;

    float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
    if (len <= 0.0f) {
        player.moving = false;
        player.sprinting = false;
        return;
    }

    player.sprinting = shiftDown && !player.exhausted && player.stamina > 0.0f;

    if (fabsf(dir.x) >= fabsf(dir.y)) {
        player.facing = (dir.x > 0.0f) ? Facing::RIGHT : Facing::LEFT;
    } else {
        player.facing = (dir.y > 0.0f) ? Facing::DOWN : Facing::UP;
    }

    dir.x /= len;
    dir.y /= len;

    float activeSpeed = player.sprinting ? (player.speed * SPRINT_MULTIPLIER) : player.speed;
    Vector2 prevPos = player.pos;
    CollisionResult col = moveAndCollide(state.maze, player, dir, activeSpeed,
                                         state.isExitUnlocked(), dt);

    float dx = player.pos.x - prevPos.x;
    float dy = player.pos.y - prevPos.y;
    player.moving = (sqrtf(dx * dx + dy * dy) > MIN_MOVE_EPSILON);
    if (!player.moving) {
        player.sprinting = false;
    }

    if (col.hitLockedExit && player.wallBumpCooldown <= 0.0f) {
        PlaySound(audio.doorLocked);
        state.showBanner(
            TextFormat("EXIT SEALED - Recover all lore keys (%d / %d) first!",
                       state.keysCollected, state.maze.getTotalChests()),
            BANNER_ERROR_COLOR, 3.2f
        );
        player.wallBumpCooldown = LOCKED_DOOR_COOLDOWN;
    } else if (col.hitWall && !player.moving && player.wallBumpCooldown <= 0.0f) {
        SetSoundPitch(audio.wallBump, 0.90f + GetRandomValue(0, 20) * 0.01f);
        PlaySound(audio.wallBump);
        player.wallBumpCooldown = WALL_BUMP_COOLDOWN;
    }
}

// =============================================================================
// Stamina & walk animation
// =============================================================================

void updateStamina(Player& player, MazeAudio& audio, float dt) {
    if (player.sprinting) {
        player.stamina -= STAMINA_DRAIN_RATE * dt;
        if (player.stamina < 0.0f) player.stamina = 0.0f;
        player.staminaRegenTimer = STAMINA_REGEN_DELAY;

        if (player.stamina <= 0.0f) {
            player.exhausted = true;
            player.sprinting = false;
            PlaySound(audio.exhaustedSfx);
        }
        return;
    }

    if (player.staminaRegenTimer > 0.0f) {
        player.staminaRegenTimer -= dt;
        if (player.staminaRegenTimer < 0.0f) player.staminaRegenTimer = 0.0f;
    } else if (player.stamina < MAX_STAMINA) {
        float regenRate = player.moving ? STAMINA_REGEN_WALK : STAMINA_REGEN_IDLE;
        player.stamina += regenRate * dt;
        if (player.stamina > MAX_STAMINA) player.stamina = MAX_STAMINA;
    }

    if (player.exhausted && player.stamina >= EXHAUSTION_RECOVERY) {
        player.exhausted = false;
    }
}

void updatePlayerAnimation(Player& player, MazeAudio& audio, int& stepCounter, float dt) {
    if (!player.moving) {
        player.animFrame = 0;
        player.animTimer = 0.0f;
        return;
    }

    float frameTime = player.sprinting ? RUN_FRAME_TIME : WALK_FRAME_TIME;
    player.animTimer += dt;
    if (player.animTimer < frameTime) return;

    player.animTimer -= frameTime;
    player.animFrame = (player.animFrame + 1) % SHEET_COLS;

    bool isFootstepFrame = player.sprinting
        ? (player.animFrame == 0 || player.animFrame == 4)
        : (player.animFrame == 2 || player.animFrame == 6);
    if (isFootstepFrame) {
        playFootstep(audio, stepCounter, player.sprinting);
    }
}

// =============================================================================
// Chest & exit tile triggers
// =============================================================================

static void finishChestChallenge(MazeGameState& state, MazeAudio& audio,
                                 const MazeCallbacks& callbacks, int row, int col,
                                 bool& exitUnlocked, bool passed) {
    if (passed) {
        state.maze.set(row, col, Cell::FLOOR);
        int chestIndex = state.keysCollected;
        if (callbacks.onChestOpened) {
            callbacks.onChestOpened(state.currentLevel, chestIndex);
        }

        int paperCount = (state.currentLevel <= 2) ? 3 : 2;
        state.keysCollected++;
        PlaySound(audio.chestOpen);

        if (state.isExitUnlocked()) {
            exitUnlocked = true;
            PlaySound(audio.doorUnlock);
            state.showBanner(
                TextFormat("Recovered %d lore papers for The Confessor!  [PERIMETER EXIT UNSEALED]", paperCount),
                BANNER_UNLOCK_COLOR, 6.0f
            );
        } else {
            state.showBanner(
                TextFormat("Recovered %d lore papers (%d / %d chests unlocked).",
                           paperCount, state.keysCollected, state.maze.getTotalChests()),
                BANNER_GOLD_COLOR, 5.0f
            );
        }
    } else {
        // Failing the rhythm ritual alerts & enrages the stalker (1.6x speed for 15s)
        // and seals the chest for 12s so the player can't re-open it to hide.
        state.monster.triggerAlert({row, col});
        state.monsterSpeedBoostTimer = MONSTER_FAIL_BOOST_DURATION;
        state.chestRetryCooldown = CHEST_FAIL_COOLDOWN;
        state.failedChest = {row, col};
        state.chestBumpBannerCooldown = 1.5f;
        state.showBanner(
            TextFormat("RITUAL FAILED - Stalker enraged (%.0fs)! Chest sealed (%.0fs)!",
                       MONSTER_FAIL_BOOST_DURATION, CHEST_FAIL_COOLDOWN),
            BANNER_ERROR_COLOR, 4.5f
        );
    }
}

static void handleChestTile(MazeGameState& state, MazeAudio& audio,
                            const MazeCallbacks& callbacks, int row, int col,
                            bool& exitUnlocked) {
    if (callbacks.onChestChallenge) {
        state.pendingChest = {row, col};
        state.phase = GamePhase::CHEST_PROMPT;
        state.player.moving = false;
        state.player.sprinting = false;
        PauseMusicStream(audio.ambience);
        StopSound(audio.lureActive);
        return;
    }

    finishChestChallenge(state, audio, callbacks, row, col, exitUnlocked, true);
}

void updateChestRitualPrompt(MazeGameState& state, MazeAudio& audio,
                             const MazeCallbacks& callbacks) {
    if (state.phase != GamePhase::CHEST_PROMPT) return;

    if (IsKeyPressed(KEY_ESCAPE)) {
        state.phase = GamePhase::PLAYING;
        state.chestRetryCooldown = CHEST_DEFER_COOLDOWN;
        state.failedChest = {-1, -1};
        state.showBanner("RITUAL DEFERRED - Return to the chest when ready.",
                         BANNER_DEFAULT_COLOR, 2.5f);
        ResumeMusicStream(audio.ambience);
        return;
    }
    if (!IsKeyPressed(KEY_ENTER) && !IsKeyPressed(KEY_SPACE)) return;

    bool passed = true;
    if (callbacks.onChestChallenge) {
        passed = callbacks.onChestChallenge(state.currentLevel, state.keysCollected,
                                             &state.externalWindowClosed);
        if (state.externalWindowClosed) return;
    }

    ResumeMusicStream(audio.ambience);
    state.phase = GamePhase::PLAYING;
    bool exitUnlocked = state.isExitUnlocked();
    finishChestChallenge(state, audio, callbacks,
                         state.pendingChest.row, state.pendingChest.col,
                         exitUnlocked, passed);
}

static void handleExitTile(MazeGameState& state, MazeAudio& audio,
                           const MazeCallbacks& callbacks) {
    StopSound(audio.lureActive);
    state.activeLure.active = false;
    state.player.moving = false;
    state.player.sprinting = false;
    state.player.animFrame = 0;

    if (callbacks.onConfessorChallenge) {
        PauseMusicStream(audio.ambience);
        bool cleared = callbacks.onConfessorChallenge(state.currentLevel, &state.externalWindowClosed);
        if (state.externalWindowClosed) return;
        if (!cleared) {
            state.returnToMenu = true;
            return;
        }
        ResumeMusicStream(audio.ambience);
    }

    // Save fastest completion time for this level (persists across New Game!)
    state.newBestTime = RecordLevelTime(state.highScores, state.currentLevel, state.timeElapsed);

    if (callbacks.onLevelCompleted) {
        callbacks.onLevelCompleted(state.currentLevel);
    }

    if (state.currentLevel >= MAX_LEVELS) {
        state.phase = GamePhase::VICTORY;
        PlaySound(audio.exitEscape);
    } else {
        state.phase = GamePhase::LEVEL_CLEAR;
        PlaySound(audio.levelClear);
    }
}

// Debug helper: unlocks remaining chests (saving their lore notes) and finishes the level.
void debugSkipCurrentLevel(MazeGameState& state, MazeAudio& audio,
                           const MazeCallbacks& callbacks) {
    int total = state.maze.getTotalChests();
    for (int i = state.keysCollected; i < total; i++) {
        if (callbacks.onChestOpened) {
            callbacks.onChestOpened(state.currentLevel, i);
        }
    }
    state.keysCollected = total;
    state.debugMode = false;
    handleExitTile(state, audio, callbacks);
}

void checkTileInteractions(MazeGameState& state, MazeAudio& audio,
                           const MazeCallbacks& callbacks) {
    Player& player = state.player;
    bool exitUnlocked = state.isExitUnlocked();

    float reachX = player.halfW * INTERACTION_HALF_SCALE;
    float reachY = player.halfH * INTERACTION_HALF_SCALE;
    int minCol = (int)floorf((player.pos.x - reachX) / TILE_SIZE);
    int maxCol = (int)floorf((player.pos.x + reachX) / TILE_SIZE);
    int minRow = (int)floorf((player.pos.y - reachY) / TILE_SIZE);
    int maxRow = (int)floorf((player.pos.y + reachY) / TILE_SIZE);

    for (int row = minRow; row <= maxRow; row++) {
        for (int col = minCol; col <= maxCol; col++) {
            if (state.phase != GamePhase::PLAYING || state.externalWindowClosed) {
                return;
            }
            Cell cell = state.maze.at(row, col);
            if (cell == Cell::CHEST) {
                if (state.chestRetryCooldown <= 0.0f) {
                    handleChestTile(state, audio, callbacks, row, col, exitUnlocked);
                } else if (state.failedChest.row == row && state.failedChest.col == col
                           && state.chestBumpBannerCooldown <= 0.0f) {
                    state.chestBumpBannerCooldown = 1.2f;
                    state.showBanner(
                        TextFormat("CHEST SEALED - %.0fs left! Escape the Stalker!",
                                   ceilf(state.chestRetryCooldown)),
                        BANNER_ERROR_COLOR, 1.5f
                    );
                }
            } else if (cell == Cell::EXIT && exitUnlocked) {
                handleExitTile(state, audio, callbacks);
            }
        }
    }
}
