#include "../maze_section.hpp"
#include "../resources/assets.hpp"
#include "../ui/debug.hpp"
#include "../world/decor.hpp"
#include "../ui/hud.hpp"
#include "../core/internal.hpp"
#include "../gameplay/physics.hpp"
#include "../render/render.hpp"

#include <cmath>

using namespace std;

// =============================================================================
// Small helpers
// =============================================================================

static Vector2 getScaledMousePosition(int viewW, int viewH) {
    Vector2 mouse = GetMousePosition();
    int screenW = GetScreenWidth();
    int screenH = GetScreenHeight();
    if (screenW > 0 && screenH > 0) {
        mouse.x *= (float)viewW / screenW;
        mouse.y *= (float)viewH / screenH;
    }
    return mouse;
}

static void triggerJumpscare(MazeGameState& state, MazeAudio& audio) {
    if (state.phase == GamePhase::JUMPSCARE || state.phase == GamePhase::GAME_OVER) {
        return;
    }
    state.phase = GamePhase::JUMPSCARE;
    state.jumpscareTimer = JUMPSCARE_DURATION;
    state.activeLure.active = false;
    state.activeLure.timer = 0.0f;
    StopSound(audio.lureActive);
    PlaySound(audio.jumpscare);
}

static void resetPlayerForLevel(MazeGameState& state) {
    state.player.pos = cellCenter(state.maze.getStart());
    state.player.facing = Facing::DOWN;
    state.player.moving = false;
    state.player.sprinting = false;
    state.player.stamina = MAX_STAMINA;
    state.player.staminaRegenTimer = 0.0f;
    state.player.exhausted = false;
    state.player.animFrame = 0;
    state.player.animTimer = 0.0f;
    state.player.wallBumpCooldown = 0.0f;
}

static void loadLevel(MazeGameState& state, MazeAudio& audio, int lvl) {
    if (lvl < 1) lvl = 1;
    if (lvl > MAX_LEVELS) lvl = MAX_LEVELS;

    state.currentLevel = lvl;
    state.levelCfg = getLevelConfig(lvl);
    state.maze = Maze(state.levelCfg.rows, state.levelCfg.cols);
    state.maze.generate(state.levelCfg.chestCount);
    state.decor = generateMazeDecor(state.maze);

    resetPlayerForLevel(state);

    state.monster.reset(state.maze, TILE_SIZE);
    state.monsterHasLos = false;

    state.activeLure = ActiveLure{};
    StopSound(audio.lureActive);

    state.keysCollected = 0;
    state.luresRemaining = state.levelCfg.lureCount;
    state.timeElapsed = 0.0f;
    state.newBestTime = false;
    state.highScores = LoadHighScores();
    state.chestRetryCooldown = 0.0f;
    state.chestBumpBannerCooldown = 0.0f;
    state.monsterSpeedBoostTimer = 0.0f;
    state.failedChest = {-1, -1};
    state.jumpscareTimer = 0.0f;
    state.heartbeatTimer = 0.0f;
    state.phase = GamePhase::PLAYING;
    state.snapCamera = true;
    state.levelFadeTimer = 0.55f;

    state.camera.target = state.player.pos;
    state.camera.rotation = 0.0f;

    if (state.levelCfg.chestCount == 0) {
        state.showBanner(
            TextFormat("LEVEL %d - Find the outer perimeter exit! Press SPACE to drop a lure.",
                       state.currentLevel),
            BANNER_LEVEL_START_COLOR, 5.0f
        );
    } else {
        state.showBanner(
            TextFormat("LEVEL %d - Recover %d lore chest%s to unseal the perimeter exit!",
                       state.currentLevel, state.levelCfg.chestCount,
                       state.levelCfg.chestCount == 1 ? "" : "s"),
            BANNER_GOLD_COLOR, 5.0f
        );
    }
}

static void restartCurrentLevel(MazeGameState& state, MazeAudio& audio) {
    loadLevel(state, audio, state.currentLevel);
}

// =============================================================================
// Input & update systems
// =============================================================================

static void handleGlobalInput(MazeGameState& state, MazeAudio& audio, bool shiftDown) {
    bool ctrlDown = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

    if ((ctrlDown && IsKeyPressed(KEY_Q)) || IsKeyPressed(KEY_F1)) {
        state.debugMode = !state.debugMode;
        state.draggingSpeedSlider = false;
        state.snapCamera = true;
    }

    if (state.debugMode) {
        for (int keyNum = 1; keyNum <= 9; keyNum++) {
            if (IsKeyPressed(KEY_ZERO + keyNum)) loadLevel(state, audio, keyNum);
        }
        if (IsKeyPressed(KEY_ZERO)) loadLevel(state, audio, MAX_LEVELS);
    }

    if (IsKeyPressed(KEY_L)) {
        state.lanternEnabled = !state.lanternEnabled;
    }
    if (IsKeyPressed(KEY_M)) {
        audio.muted = !audio.muted;
        SetMasterVolume(audio.muted ? 0.0f : 1.0f);
    }
    if (IsKeyPressed(KEY_F11)) {
        ToggleBorderlessWindowed();
    }

    if ((IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) && state.phase == GamePhase::PLAYING) {
        setMazePaused(state, audio, !state.paused);
    } else if (IsKeyPressed(KEY_ESCAPE) &&
               state.phase != GamePhase::PLAYING &&
               state.phase != GamePhase::JUMPSCARE) {
        state.returnToMenu = true;
        return;
    }

    if (!state.paused) {
        bool retryPressed = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_R);
        if (state.phase == GamePhase::PLAYING && IsKeyPressed(KEY_R)) {
            loadLevel(state, audio, shiftDown ? 1 : state.currentLevel);
        } else if (state.phase == GamePhase::GAME_OVER && retryPressed) {
            loadLevel(state, audio, shiftDown ? 1 : state.currentLevel);
        } else if (state.phase == GamePhase::LEVEL_CLEAR) {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                loadLevel(state, audio, state.currentLevel + 1);
            } else if (IsKeyPressed(KEY_R)) {
                loadLevel(state, audio, state.currentLevel);
            }
        } else if (state.phase == GamePhase::VICTORY && retryPressed) {
            loadLevel(state, audio, 1);
        }
    }

    float wheel = GetMouseWheelMove();
    if (!state.debugMode && state.phase == GamePhase::PLAYING && wheel != 0.0f) {
        state.userZoom = clampf(state.userZoom + wheel * ZOOM_STEP, ZOOM_MIN, ZOOM_MAX);
    }
}

static void updateLure(MazeGameState& state, MazeAudio& audio, float dt) {
    if (IsKeyPressed(KEY_SPACE)) {
        if (state.activeLure.active) {
            state.showBanner("Lure already active - wait for the sound to fade!",
                             BANNER_DEFAULT_COLOR, 1.8f);
        } else if (state.luresRemaining <= 0) {
            state.showBanner("No lures remaining on this level!",
                             BANNER_ERROR_COLOR, 2.0f);
        } else {
            int playerRow = (int)floorf(state.player.pos.y / TILE_SIZE);
            int playerCol = (int)floorf(state.player.pos.x / TILE_SIZE);
            if (state.maze.isWalkable(playerRow, playerCol, false)) {
                state.luresRemaining--;
                state.activeLure.active = true;
                state.activeLure.cell = {playerRow, playerCol};
                state.activeLure.pos = cellCenter(state.activeLure.cell);
                state.activeLure.duration = LURE_DURATION;
                state.activeLure.timer = LURE_DURATION;
                StopSound(audio.lureActive);
                PlaySound(audio.lureActive);
                state.showBanner("LURE ACTIVATED (5.0s) - Move away before it stops!",
                                 BANNER_LURE_COLOR, 2.6f);
            }
        }
    }

    if (state.activeLure.active) {
        state.activeLure.timer -= dt;
        if (state.activeLure.timer <= 0.0f) {
            state.activeLure.active = false;
            state.activeLure.timer = 0.0f;
            StopSound(audio.lureActive);
        }
    }
}

static void updateMonsterAndAudio(MazeGameState& state, MazeAudio& audio, float dt) {
    // Apply a temporary 1.6x speed boost across all states after a failed Rhythm Ritual
    LevelConfig activeCfg = state.levelCfg;
    if (state.monsterSpeedBoostTimer > 0.0f) {
        activeCfg.monsterSearchSpeed *= MONSTER_FAIL_BOOST_MULT;
        activeCfg.monsterInvestigateSpeed *= MONSTER_FAIL_BOOST_MULT;
        activeCfg.monsterChaseSpeed *= MONSTER_FAIL_BOOST_MULT;
    }

    MonsterUpdateEvents events = state.monster.update(
        state.maze, activeCfg, state.player.pos, state.player.sprinting,
        TILE_SIZE, state.activeLure, dt
    );
    state.monsterHasLos = events.hasLos;

    if (events.capturedPlayer) {
        triggerJumpscare(state, audio);
        return;
    }

    if (events.enteredChase) {
        PlaySound(audio.chaseSting);
    }

    float dx = state.monster.getPos().x - state.player.pos.x;
    float dy = state.monster.getPos().y - state.player.pos.y;
    float distTiles = sqrtf(dx * dx + dy * dy) / TILE_SIZE;

    if (events.stepped && distTiles < MONSTER_STEP_HEAR_TILES) {
        playMonsterStep(audio, state.monsterStepCounter,
                        state.monster.getPos(), state.player.pos, distTiles);
    }

    bool danger = (distTiles < HEARTBEAT_DIST_TILES ||
                   state.monster.getState() == MonsterState::CHASE);
    if (!danger) {
        state.heartbeatTimer = 0.0f;
        return;
    }

    state.heartbeatTimer -= dt;
    if (state.heartbeatTimer <= 0.0f) {
        float proximity = clampf(1.0f - distTiles / HEARTBEAT_RANGE_TILES, 0.15f, 1.0f);
        SetSoundVolume(audio.heartbeat, HEARTBEAT_MIN_VOL + HEARTBEAT_VOL_SCALE * proximity);
        PlaySound(audio.heartbeat);
        state.heartbeatTimer = HEARTBEAT_MAX_INTERVAL - HEARTBEAT_MIN_GAP_SCALE * proximity;
    }
}

static void updateGameplay(MazeGameState& state, MazeAudio& audio, const MazeCallbacks& callbacks,
                           bool shiftDown, float dt) {
    if (state.player.wallBumpCooldown > 0.0f) state.player.wallBumpCooldown -= dt;
    if (state.chestRetryCooldown > 0.0f) {
        state.chestRetryCooldown -= dt;
        if (state.chestRetryCooldown <= 0.0f) {
            state.chestRetryCooldown = 0.0f;
            state.failedChest = {-1, -1};
        }
    }
    if (state.chestBumpBannerCooldown > 0.0f) state.chestBumpBannerCooldown -= dt;
    if (state.monsterSpeedBoostTimer > 0.0f) {
        state.monsterSpeedBoostTimer -= dt;
        if (state.monsterSpeedBoostTimer < 0.0f) state.monsterSpeedBoostTimer = 0.0f;
    }
    if (state.bannerTimer > 0.0f) state.bannerTimer -= dt;

    if (state.phase == GamePhase::JUMPSCARE) {
        state.jumpscareTimer -= dt;
        if (state.jumpscareTimer <= 0.0f) {
            state.phase = GamePhase::GAME_OVER;
        }
        return;
    }

    if (state.phase != GamePhase::PLAYING || state.paused) {
        return;
    }

    if (!state.timerPaused) {
        state.timeElapsed += dt;
    }

    updateLure(state, audio, dt);
    updatePlayerMovement(state, audio, shiftDown, dt);
    updateStamina(state.player, audio, dt);
    updatePlayerAnimation(state.player, audio, state.stepCounter, dt);
    checkTileInteractions(state, audio, callbacks);

    if (state.phase == GamePhase::PLAYING) {
        updateMonsterAndAudio(state, audio, dt);
    }
}

static ViewBounds updateCamera(MazeGameState& state, const DebugLayout& dbg,
                               int viewW, int viewH, float dt) {
    float worldW = state.maze.getCols() * TILE_SIZE;
    float worldH = state.maze.getRows() * TILE_SIZE;

    if (state.debugMode) {
        float availW = dbg.panel.x - dbg.pad * 2.0f;
        float availH = viewH - dbg.pad * 2.0f;
        if (availW < 100.0f) availW = 100.0f;
        if (availH < 100.0f) availH = 100.0f;

        float zoomX = availW / worldW;
        float zoomY = availH / worldH;
        state.camera.zoom = (zoomX < zoomY) ? zoomX : zoomY;
        state.camera.offset = {dbg.pad + availW * 0.5f, viewH * 0.5f};
        state.camera.target = {worldW * 0.5f, worldH * 0.5f};
        state.snapCamera = false;
    } else {
        state.camera.offset = {viewW * 0.5f, viewH * 0.5f};
        float baseZoom = (float)viewH / (TILE_SIZE * VISIBLE_TILES_VERTICAL);
        float zoom = baseZoom * state.userZoom;
        state.camera.zoom = (zoom > CAMERA_MIN_ZOOM) ? zoom : CAMERA_MIN_ZOOM;

        float halfW = (viewW * 0.5f) / state.camera.zoom;
        float halfH = (viewH * 0.5f) / state.camera.zoom;

        Vector2 target = state.player.pos;
        if (worldW > halfW * 2.0f) {
            target.x = clampf(target.x, halfW, worldW - halfW);
        } else {
            target.x = worldW * 0.5f;
        }
        if (worldH > halfH * 2.0f) {
            target.y = clampf(target.y, halfH, worldH - halfH);
        } else {
            target.y = worldH * 0.5f;
        }

        if (state.snapCamera) {
            state.camera.target = target;
            state.snapCamera = false;
        } else {
            float alpha = 1.0f - expf(-CAMERA_SMOOTHING * dt);
            state.camera.target.x += (target.x - state.camera.target.x) * alpha;
            state.camera.target.y += (target.y - state.camera.target.y) * alpha;
        }
    }

    Vector2 topLeft = GetScreenToWorld2D({0.0f, 0.0f}, state.camera);
    Vector2 bottomRight = GetScreenToWorld2D({(float)viewW, (float)viewH}, state.camera);

    ViewBounds bounds;
    bounds.startRow = (int)floorf(topLeft.y / TILE_SIZE) - 1;
    bounds.endRow = (int)ceilf(bottomRight.y / TILE_SIZE) + 1;
    bounds.startCol = (int)floorf(topLeft.x / TILE_SIZE) - 1;
    bounds.endCol = (int)ceilf(bottomRight.x / TILE_SIZE) + 1;

    if (bounds.startRow < 0) bounds.startRow = 0;
    if (bounds.startCol < 0) bounds.startCol = 0;
    if (bounds.endRow > state.maze.getRows() - 1) bounds.endRow = state.maze.getRows() - 1;
    if (bounds.endCol > state.maze.getCols() - 1) bounds.endCol = state.maze.getCols() - 1;
    return bounds;
}

// =============================================================================
// Main loop
// =============================================================================

MazeSessionExit RunMazeSection(int startLevel, const MazeCallbacks& callbacks) {
    MazeAudio audio = loadMazeAudio();
    MazeTextures textures = loadMazeTextures();
    CleanFont pauseSerif = LoadCleanSerifFont(72);
    CleanFont pauseSans = LoadCleanSansFont(40);

    MazeGameState state;
    loadLevel(state, audio, startLevel);

    while (!WindowShouldClose() &&
           !state.returnToMenu &&
           !state.exitGameRequested &&
           !state.externalWindowClosed) {
        float dt = GetFrameTime();
        if (dt > MAX_FRAME_DT) dt = MAX_FRAME_DT;
        if (!state.paused) {
            UpdateMusicStream(audio.ambience);
        }

        int viewW = GetRenderWidth();
        int viewH = GetRenderHeight();
        float uiScale = (float)viewH / UI_REF_HEIGHT;
        if (uiScale < 1.0f) uiScale = 1.0f;

        Vector2 mousePos = getScaledMousePosition(viewW, viewH);
        bool shiftDown = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);

        if (state.phase == GamePhase::CHEST_PROMPT) {
            updateChestRitualPrompt(state, audio, callbacks);
        } else {
            handleGlobalInput(state, audio, shiftDown);
        }
        if (state.returnToMenu) break;

        updateGameplay(state, audio, callbacks, shiftDown, dt);

        DebugLayout dbg = buildDebugLayout(viewW, viewH, uiScale);
        if (state.phase != GamePhase::CHEST_PROMPT) {
            handleDebugSliderInput(state, dbg, mousePos);
        }
        ViewBounds view = updateCamera(state, dbg, viewW, viewH, dt);

        float timeSec = (float)GetTime();
        float exitPulse = 0.85f + 0.15f * sinf(timeSec * 3.5f);
        float lanternFlicker = 1.0f
                             + 0.06f * sinf(timeSec * 11.3f)
                             + 0.04f * cosf(timeSec * 17.7f);

        BeginDrawing();
        ClearBackground(BG_CLEAR);

        BeginMode2D(state.camera);
        drawMazeTiles(state.maze, textures, view, state.isExitUnlocked(), exitPulse,
                      state.failedChest, state.chestRetryCooldown, pauseSans);
        drawMazeDecor(state.decor, textures, view, timeSec);
        drawActiveLure(state.activeLure, textures, pauseSans, timeSec);
        drawPlayerSprite(state.player, textures, lanternFlicker);
        drawMonsterSprite(state.monster, state.currentLevel, textures);
        drawDebugWorldOverlays(state);
        EndMode2D();

        drawLanternOverlay(state, textures, viewW, viewH, uiScale, timeSec);

        if (state.levelFadeTimer > 0.0f) {
            state.levelFadeTimer -= dt;
            if (state.levelFadeTimer < 0.0f) state.levelFadeTimer = 0.0f;
        }
        if (state.phase != GamePhase::JUMPSCARE) {
            if (state.debugMode && state.phase != GamePhase::CHEST_PROMPT) {
                drawDebugSidebar(state, audio, callbacks, pauseSans, dbg, uiScale, mousePos, loadLevel);
            } else {
                drawMazeHud(state, audio, textures, pauseSans, viewW, viewH, uiScale, mousePos, timeSec);
            }
            drawStatusBanner(state, pauseSans, viewW, viewH, uiScale, dbg.panel.x);
        } else {
            drawJumpscareScreen(state, textures, viewW, viewH, uiScale);
        }

        if (state.phase == GamePhase::CHEST_PROMPT) {
            drawChestRitualPrompt(state, textures, pauseSans, viewW, viewH, timeSec);
        }
        drawPauseMenu(state, audio, callbacks, pauseSerif, pauseSans,
                      viewW, viewH, uiScale, mousePos, restartCurrentLevel);
        drawEndOverlay(state, pauseSans, viewW, viewH, uiScale);

        drawFadeOverlay(viewW, viewH, state.levelFadeTimer / 0.55f);
        EndDrawing();
    }

    unloadMazeTextures(textures);
    unloadMazeAudio(audio);
    pauseSerif.unload();
    pauseSans.unload();

    if (WindowShouldClose() || state.externalWindowClosed) {
        return MazeSessionExit::WINDOW_CLOSED;
    }
    if (state.exitGameRequested) {
        return MazeSessionExit::EXIT_GAME;
    }
    return MazeSessionExit::RETURN_TO_MENU;
}
