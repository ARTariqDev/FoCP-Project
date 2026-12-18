#include "penalty.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

// ============================================================================
// Internal Helpers & Cross-Version Raylib Compatibility (5.x and 6.0)
// ============================================================================

static constexpr float P_PI = 3.14159265358979323846f;

static float ClampF(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static float LerpF(float a, float b, float t) {
    return a + (b - a) * t;
}

static float RandF(float lo, float hi) {
    return lo + (hi - lo) * ((float)GetRandomValue(0, 10000) / 10000.0f);
}

static Color ScaleAlpha(Color c, float scale) {
    float a = ClampF((float)c.a * scale, 0.0f, 255.0f);
    return Color{ c.r, c.g, c.b, (unsigned char)a };
}

static void DrawRadialGlow(Vector2 center, float radius, Color inner, Color outer) {
#if defined(RAYLIB_VERSION_MAJOR) && (RAYLIB_VERSION_MAJOR >= 6)
    DrawCircleGradient(center, radius, inner, outer);
#else
    DrawCircleGradient((int)center.x, (int)center.y, radius, inner, outer);
#endif
}

// Entry index mapping: 0 = Left Corridor, 1 = Iron Grate, 2 = Right Catacomb, 3 = Rear Alcove
static RoomView EntryToView(int entryIndex) {
    switch (entryIndex) {
        case 0: return VIEW_LEFT_CORRIDOR;
        case 1: return VIEW_IRON_GRATE;
        case 2: return VIEW_RIGHT_CATACOMB;
        default: return VIEW_REAR_ALCOVE;
    }
}

static const char* GetViewName(RoomView view) {
    switch (view) {
        case VIEW_CELL:           return "DUNGEON CELL (CENTER)";
        case VIEW_LEFT_CORRIDOR:  return "LEFT STONE CORRIDOR";
        case VIEW_IRON_GRATE:     return "CENTER IRON GRATE";
        case VIEW_RIGHT_CATACOMB: return "RIGHT CATACOMB";
        case VIEW_REAR_ALCOVE:    return "REAR DUNGEON ALCOVE";
        default:                  return "DARK DUNGEON";
    }
}

static const char* GetEntryShortName(int entryIndex) {
    switch (entryIndex) {
        case 0: return "LEFT CORRIDOR";
        case 1: return "IRON GRATE";
        case 2: return "RIGHT CATACOMB";
        default: return "REAR ALCOVE";
    }
}

// Raylib SetSoundPan: 1.0 = LEFT, 0.5 = CENTER, 0.0 = RIGHT
static float GetEntryAudioPan(int entryIndex, RoomView currentView) {
    if (EntryToView(entryIndex) == currentView) {
        return 0.50f; // Directly in front of you!
    }
    switch (entryIndex) {
        case 0: return 0.90f; // Strong left ear
        case 1: return 0.50f; // Center
        case 2: return 0.10f; // Strong right ear
        default: return 0.50f; // Behind you
    }
}

// Resolves asset paths cleanly whether run from repo root (`make run penalty`)
// or from inside `penalty/`.
static bool ResolveAssetPath(const char* relFromPenalty, char* outBuf, size_t outSize) {
    std::snprintf(outBuf, outSize, "penalty/%s", relFromPenalty);
    if (FileExists(outBuf)) return true;

    std::snprintf(outBuf, outSize, "%s", relFromPenalty);
    if (FileExists(outBuf)) return true;

    return false;
}

static Texture2D LoadPixelTexture(const char* relPath, bool* okOut) {
    char pathBuf[256];
    if (ResolveAssetPath(relPath, pathBuf, sizeof(pathBuf))) {
        Texture2D tex = LoadTexture(pathBuf);
        if (tex.id != 0) {
            SetTextureFilter(tex, TEXTURE_FILTER_POINT); // Keep dungeon pixel art razor-sharp
            if (okOut) *okOut = true;
            return tex;
        }
    }
    if (okOut) *okOut = false;
    return Texture2D{};
}

static Sound LoadSoundSafe(const char* relPath) {
    char pathBuf[256];
    if (ResolveAssetPath(relPath, pathBuf, sizeof(pathBuf))) {
        return LoadSound(pathBuf);
    }
    return Sound{};
}

static void PlaySoundSafe(const PenaltyAssets* assets, Sound s, float volume, float pan, float pitch = 1.0f) {
    if (assets == nullptr || !assets->audioReady || s.frameCount == 0) return;
    SetSoundVolume(s, ClampF(volume, 0.0f, 1.0f));
    SetSoundPan(s, ClampF(pan, 0.05f, 0.95f));
    SetSoundPitch(s, pitch);
    PlaySound(s);
}

static void SetAudioCueBanner(PenaltyState* state, const char* msg, Color col, float duration = 2.0f) {
    std::snprintf(state->audioCueText, sizeof(state->audioCueText), "%s", msg);
    state->audioCueColor = col;
    state->audioCueTimer = duration;
}

// ============================================================================
// Level Difficulty Scaling (Balanced & Accessible across Early / Mid / Late)
// ============================================================================

PenaltyConfig GetPenaltyConfigForLevel(int level) {
    if (level < 1) level = 1;
    int tier = level - 1;
    if (tier > 6) tier = 6;

    PenaltyConfig cfg = {};
    cfg.level                = level;
    cfg.shiftDuration        = 24.0f + (float)tier * 3.0f;               // 24s -> 42s (12AM..6AM)
    cfg.maxConcurrentThreats = (level <= 2) ? 1 : ((level <= 5) ? 2 : 3);
    cfg.spawnCooldownMin     = ClampF(3.6f - tier * 0.28f, 1.90f, 3.6f); // Generous spacing
    cfg.spawnCooldownMax     = ClampF(5.0f - tier * 0.34f, 2.90f, 5.0f);
    cfg.breakInDurationMin   = ClampF(10.5f - tier * 0.65f, 6.50f, 10.5f);
    cfg.breakInDurationMax   = ClampF(13.0f - tier * 0.72f, 8.20f, 13.0f);
    cfg.flashCooldown        = ClampF(0.52f - tier * 0.025f, 0.38f, 0.52f);
    cfg.dimBeamRadius        = 270.0f;                                   // Wide, comfortable beam circumference
    cfg.burstBeamRadius      = 500.0f;                                   // Massive bright burst-flash cone
    return cfg;
}

// ============================================================================
// Asset Loading & Cleanup
// ============================================================================

void LoadPenaltyAssets(PenaltyAssets* assets) {
    if (assets == nullptr) return;
    std::memset(assets, 0, sizeof(PenaltyAssets));

    // Pixel-art first-person dungeon chamber & passage scenes
    assets->viewTextures[VIEW_CELL]           = LoadPixelTexture("assets/dungeon_center.png", &assets->hasViewTexture[VIEW_CELL]);
    assets->viewTextures[VIEW_LEFT_CORRIDOR]  = LoadPixelTexture("assets/dungeon_left.png",   &assets->hasViewTexture[VIEW_LEFT_CORRIDOR]);
    assets->viewTextures[VIEW_IRON_GRATE]     = LoadPixelTexture("assets/dungeon_grate.png",  &assets->hasViewTexture[VIEW_IRON_GRATE]);
    assets->viewTextures[VIEW_RIGHT_CATACOMB] = LoadPixelTexture("assets/dungeon_right.png",  &assets->hasViewTexture[VIEW_RIGHT_CATACOMB]);
    assets->viewTextures[VIEW_REAR_ALCOVE]    = LoadPixelTexture("assets/dungeon_rear.png",   &assets->hasViewTexture[VIEW_REAR_ALCOVE]);

    // Transparent horror monster pixel sprites
    assets->faceTextures[0] = LoadPixelTexture("assets/face_hollow.png",   &assets->hasFaceTexture[0]);
    assets->faceTextures[1] = LoadPixelTexture("assets/face_splitjaw.png", &assets->hasFaceTexture[1]);
    assets->faceTextures[2] = LoadPixelTexture("assets/face_watcher.png",  &assets->hasFaceTexture[2]);

    // Full-screen pixel-art jumpscare
    assets->jumpscareTexture = LoadPixelTexture("assets/jumpscare.png", &assets->hasJumpscareTexture);

    // Sound effects
    assets->audioReady = IsAudioDeviceReady();
    if (assets->audioReady) {
        assets->sfxAmbient      = LoadSoundSafe("sounds/ambient_drone.wav");
        assets->sfxFootsteps    = LoadSoundSafe("sounds/footsteps_creak.wav");
        assets->sfxBreathing    = LoadSoundSafe("sounds/breathing.wav");
        assets->sfxClosetRattle = LoadSoundSafe("sounds/closet_rattle.wav");
        assets->sfxBedRustle    = LoadSoundSafe("sounds/bed_rustle.wav");
        assets->sfxDoorMove     = LoadSoundSafe("sounds/door_move.wav");
        assets->sfxFlashBurst   = LoadSoundSafe("sounds/flash_burst.wav");
        assets->sfxEmptyClick   = LoadSoundSafe("sounds/empty_click.wav");
        assets->sfxRepelShriek  = LoadSoundSafe("sounds/repel_shriek.wav");
        assets->sfxHeartbeat    = LoadSoundSafe("sounds/heartbeat.wav");
        assets->sfxJumpscare    = LoadSoundSafe("sounds/jumpscare.wav");
        assets->sfxDawnChime    = LoadSoundSafe("sounds/dawn_chime.wav");
    }

    assets->loaded = true;
}

void UnloadPenaltyAssets(PenaltyAssets* assets) {
    if (assets == nullptr || !assets->loaded) return;

    for (int i = 0; i < 5; ++i) {
        if (assets->hasViewTexture[i]) {
            UnloadTexture(assets->viewTextures[i]);
            assets->hasViewTexture[i] = false;
        }
    }
    for (int i = 0; i < PENALTY_FACE_VARIANTS; ++i) {
        if (assets->hasFaceTexture[i]) {
            UnloadTexture(assets->faceTextures[i]);
            assets->hasFaceTexture[i] = false;
        }
    }
    if (assets->hasJumpscareTexture) {
        UnloadTexture(assets->jumpscareTexture);
        assets->hasJumpscareTexture = false;
    }

    if (assets->audioReady && IsAudioDeviceReady()) {
        auto safeUnload = [](Sound& s) {
            if (s.frameCount > 0) {
                UnloadSound(s);
                s = Sound{};
            }
        };
        safeUnload(assets->sfxAmbient);
        safeUnload(assets->sfxFootsteps);
        safeUnload(assets->sfxBreathing);
        safeUnload(assets->sfxClosetRattle);
        safeUnload(assets->sfxBedRustle);
        safeUnload(assets->sfxDoorMove);
        safeUnload(assets->sfxFlashBurst);
        safeUnload(assets->sfxEmptyClick);
        safeUnload(assets->sfxRepelShriek);
        safeUnload(assets->sfxHeartbeat);
        safeUnload(assets->sfxJumpscare);
        safeUnload(assets->sfxDawnChime);
    }

    assets->loaded = false;
}

// ============================================================================
// Lifecycle: Init, Reset, Cleanup
// ============================================================================

void InitPenalty(PenaltyState* state, int level, int screenWidth, int screenHeight) {
    if (state == nullptr) return;
    std::memset(state, 0, sizeof(PenaltyState));

    state->screenWidth     = screenWidth;
    state->screenHeight    = screenHeight;
    state->lightMask       = LoadRenderTexture(screenWidth, screenHeight);
    state->lightMaskLoaded = (state->lightMask.id != 0);
    state->attemptCount    = 0;

    ResetPenalty(state, level);
}

void ResetPenalty(PenaltyState* state, int level) {
    if (state == nullptr) return;

    state->config              = GetPenaltyConfigForLevel(level);
    state->phase               = PENALTY_PHASE_INTRO;
    state->currentView         = VIEW_CELL;
    state->pendingView         = VIEW_CELL;
    state->viewTransitionTimer = 0.0f;
    state->viewTransitionMax   = 0.14f;

    state->phaseTimer          = 0.0f;
    state->shiftTimeRemaining  = state->config.shiftDuration;
    state->totalElapsed        = 0.0f;
    state->facesRepelled       = 0;
    state->flashesFired        = 0;
    state->attemptCount       += 1;

    state->lookOffset          = Vector2{ 0.0f, 0.0f };
    state->beamPos             = Vector2{ (float)state->screenWidth * 0.5f, (float)state->screenHeight * 0.5f };
    state->flashCooldownTimer  = 0.0f;
    state->flashVisualTimer    = 0.0f;
    state->flashVisualMax      = 0.30f;
    state->flashGlareAlpha     = 0.0f;
    state->ambientFlicker      = 1.0f;

    state->screenShakeTimer     = 0.0f;
    state->screenShakeIntensity = 0.0f;
    state->currentShakeOffset   = Vector2{ 0.0f, 0.0f };
    state->heartbeatTimer       = 0.0f;
    state->ambientLoopTimer     = 0.1f;
    state->jumpscareVariant     = 0;
    state->jumpscareEntry       = 0;

    state->audioCueText[0]     = '\0';
    state->audioCueTimer       = 0.0f;
    state->audioCueColor       = Color{ 210, 185, 130, 255 };

    for (int i = 0; i < PENALTY_NUM_ENTRIES; ++i) {
        state->threats[i] = GuiltThreat{};
    }
    for (int i = 0; i < PENALTY_MAX_PARTICLES; ++i) {
        state->particles[i] = PenaltyParticle{};
    }

    state->nextSpawnTimer = 2.0f;
}

void CleanupPenalty(PenaltyState* state) {
    if (state == nullptr) return;
    if (state->lightMaskLoaded) {
        UnloadRenderTexture(state->lightMask);
        state->lightMaskLoaded = false;
    }
}

// ============================================================================
// First-Person Monster Anchor Positions & Interactive Dungeon Cell Zones
// ============================================================================

// Computes where a monster appears on screen inside its passage as it approaches (progress 0..1).
static Vector2 GetMonsterScreenPos(const PenaltyState* state, int entryIndex, float progress, float* outSize) {
    const float sw = (float)state->screenWidth;
    const float sh = (float)state->screenHeight;
    float p = ClampF(progress, 0.0f, 1.0f);
    float depthCurve = p * p * 0.42f + p * 0.58f;

    Vector2 pos = { sw * 0.5f, sh * 0.5f };
    float size = LerpF(145.0f, 520.0f, depthCurve);

    switch (entryIndex) {
        case 0: // Left Stone Corridor: emerges from vanishing tunnel center-right
            pos.x = LerpF(sw * 0.60f, sw * 0.52f, depthCurve);
            pos.y = LerpF(sh * 0.48f, sh * 0.54f, depthCurve);
            size  = LerpF(140.0f, 520.0f, depthCurve);
            break;
        case 1: // Center Iron Grate: peers right through the cracked iron cell bars
            pos.x = sw * 0.50f;
            pos.y = LerpF(sh * 0.46f, sh * 0.52f, depthCurve);
            size  = LerpF(165.0f, 500.0f, depthCurve);
            break;
        case 2: // Right Catacomb: emerges from left-center tunnel shadow
            pos.x = LerpF(sw * 0.34f, sw * 0.48f, depthCurve);
            pos.y = LerpF(sh * 0.48f, sh * 0.54f, depthCurve);
            size  = LerpF(140.0f, 520.0f, depthCurve);
            break;
        case 3: // Rear Dungeon Alcove: rises from the dark chained recess behind you
            pos.x = LerpF(sw * 0.50f, sw * 0.50f, depthCurve);
            pos.y = LerpF(sh * 0.44f, sh * 0.51f, depthCurve);
            size  = LerpF(160.0f, 530.0f, depthCurve);
            break;
    }

    pos.x += state->lookOffset.x + state->currentShakeOffset.x;
    pos.y += state->lookOffset.y + state->currentShakeOffset.y;

    if (outSize != nullptr) *outSize = size;
    return pos;
}

static Rectangle GetCellHotspot(int entryIndex, int sw, int sh) {
    switch (entryIndex) {
        case 0: return Rectangle{ sw * 0.05f, sh * 0.14f, sw * 0.21f, sh * 0.72f }; // Left stone arch
        case 1: return Rectangle{ sw * 0.37f, sh * 0.22f, sw * 0.26f, sh * 0.58f }; // Center iron grate
        case 2: return Rectangle{ sw * 0.74f, sh * 0.14f, sw * 0.21f, sh * 0.72f }; // Right catacomb arch
        default: return Rectangle{ sw * 0.26f, sh * 0.87f, sw * 0.48f, sh * 0.10f }; // Turn around to Rear Alcove
    }
}

static void SpawnParticles(PenaltyState* state, Vector2 origin, int count, Color baseCol) {
    int spawned = 0;
    for (int i = 0; i < PENALTY_MAX_PARTICLES && spawned < count; ++i) {
        if (!state->particles[i].active) {
            float ang = RandF(0.0f, 2.0f * P_PI);
            float spd = RandF(65.0f, 290.0f);
            state->particles[i].active  = true;
            state->particles[i].pos     = origin;
            state->particles[i].vel     = Vector2{ cosf(ang) * spd, sinf(ang) * spd };
            state->particles[i].maxLife = RandF(0.28f, 0.72f);
            state->particles[i].life    = state->particles[i].maxLife;
            state->particles[i].size    = RandF(3.0f, 7.5f);
            state->particles[i].color   = baseCol;
            spawned++;
        }
    }
}

// ============================================================================
// Threat Spawning, View Navigation & Burst-Flash Repel
// ============================================================================

static void SwitchView(PenaltyState* state, const PenaltyAssets* assets, RoomView target) {
    if (state->currentView == target && state->pendingView == target) return;
    state->pendingView         = target;
    state->viewTransitionTimer = state->viewTransitionMax;
    PlaySoundSafe(assets, assets->sfxDoorMove, 0.55f, 0.50f, RandF(0.92f, 1.08f));
}

static int CountActiveApproachingThreats(const PenaltyState* state) {
    int n = 0;
    for (int i = 0; i < PENALTY_NUM_ENTRIES; ++i) {
        if (state->threats[i].active && state->threats[i].status == THREAT_APPROACHING) n++;
    }
    return n;
}

static void PlayEntryApproachCue(PenaltyState* state, const PenaltyAssets* assets, int entryIndex, float intensity) {
    float pan = GetEntryAudioPan(entryIndex, state->currentView);
    switch (entryIndex) {
        case 0:
            PlaySoundSafe(assets, assets->sfxFootsteps, 0.58f + 0.34f * intensity, pan, RandF(0.90f, 1.04f));
            SetAudioCueBanner(state, "[Heavy footsteps echoing in LEFT CORRIDOR...]", Color{ 235, 185, 115, 255 });
            break;
        case 1:
            PlaySoundSafe(assets, assets->sfxClosetRattle, 0.58f + 0.34f * intensity, pan, RandF(0.94f, 1.08f));
            SetAudioCueBanner(state, "[Iron chains rattling at the CENTER GRATE...]", Color{ 235, 185, 115, 255 });
            break;
        case 2:
            PlaySoundSafe(assets, assets->sfxFootsteps, 0.58f + 0.34f * intensity, pan, RandF(0.88f, 1.02f));
            SetAudioCueBanner(state, "[Footsteps scraping in RIGHT CATACOMB...]", Color{ 235, 185, 115, 255 });
            break;
        case 3:
            PlaySoundSafe(assets, assets->sfxBedRustle, 0.60f + 0.32f * intensity, pan, RandF(0.88f, 1.02f));
            SetAudioCueBanner(state, "[Chains & bones shifting in REAR ALCOVE...]", Color{ 235, 175, 120, 255 });
            break;
    }
}

static void TrySpawnThreat(PenaltyState* state, const PenaltyAssets* assets) {
    if (CountActiveApproachingThreats(state) >= state->config.maxConcurrentThreats) return;

    int freeEntries[PENALTY_NUM_ENTRIES];
    int freeCount = 0;
    int offscreenEntries[PENALTY_NUM_ENTRIES];
    int offscreenCount = 0;

    for (int i = 0; i < PENALTY_NUM_ENTRIES; ++i) {
        if (!state->threats[i].active) {
            freeEntries[freeCount++] = i;
            if (EntryToView(i) != state->currentView) {
                offscreenEntries[offscreenCount++] = i;
            }
        }
    }
    if (freeCount == 0) return;

    int chosen = (offscreenCount > 0 && GetRandomValue(0, 100) < 82)
        ? offscreenEntries[GetRandomValue(0, offscreenCount - 1)]
        : freeEntries[GetRandomValue(0, freeCount - 1)];

    GuiltThreat& t = state->threats[chosen];
    t.active            = true;
    t.status            = THREAT_APPROACHING;
    t.entryIndex        = chosen;
    t.variant           = GetRandomValue(0, PENALTY_FACE_VARIANTS - 1);
    t.timer             = 0.0f;
    t.breakInDuration   = RandF(state->config.breakInDurationMin, state->config.breakInDurationMax);
    t.repelDuration     = 0.55f;
    t.jitterSeed        = RandF(0.0f, 100.0f);
    t.midCuePlayed      = false;
    t.breathCuePlayed   = false;
    t.breathRepeatTimer = 0.0f;

    PlayEntryApproachCue(state, assets, chosen, 0.25f);
}

static void TriggerBurstFlash(PenaltyState* state, const PenaltyAssets* assets) {
    if (state->flashCooldownTimer > 0.0f) {
        PlaySoundSafe(assets, assets->sfxEmptyClick, 0.60f, 0.50f);
        return;
    }

    state->flashCooldownTimer   = state->config.flashCooldown;
    state->flashVisualTimer     = state->flashVisualMax;
    state->flashGlareAlpha      = 0.28f;
    state->flashesFired        += 1;
    state->screenShakeTimer     = 0.11f;
    state->screenShakeIntensity = 4.5f;

    PlaySoundSafe(assets, assets->sfxFlashBurst, 0.85f, 0.50f, RandF(0.96f, 1.04f));

    // Check if the player is looking into a corridor / grate / alcove with a lurking monster
    if (state->currentView != VIEW_CELL) {
        int entryIdx = (int)state->currentView - 1;
        if (entryIdx >= 0 && entryIdx < PENALTY_NUM_ENTRIES) {
            GuiltThreat& t = state->threats[entryIdx];
            if (t.active && t.status == THREAT_APPROACHING) {
                float progress = ClampF(t.timer / t.breakInDuration, 0.0f, 1.0f);
                float monsterSize = 200.0f;
                Vector2 monsterPos = GetMonsterScreenPos(state, entryIdx, progress, &monsterSize);

                float dx = state->beamPos.x - monsterPos.x;
                float dy = state->beamPos.y - monsterPos.y;
                float dist = sqrtf(dx * dx + dy * dy);
                // Generous hit radius matching the larger burst-flash circumference
                float hitRadius = state->config.burstBeamRadius * 0.96f + monsterSize * 0.45f;

                if (dist <= hitRadius) {
                    t.status = THREAT_REPELLED;
                    t.timer  = 0.0f;
                    state->facesRepelled += 1;
                    state->screenShakeTimer     = 0.20f;
                    state->screenShakeIntensity = 8.0f;

                    SpawnParticles(state, monsterPos, 28, Color{ 255, 240, 200, 235 });
                    SpawnParticles(state, monsterPos, 14, Color{ 200, 42, 42, 220 });

                    PlaySoundSafe(assets, assets->sfxRepelShriek, 0.90f, 0.50f, RandF(0.94f, 1.08f));
                    SetAudioCueBanner(state, "[IT SHRIEKS AND RETREATS INTO THE SHADOWS!]", Color{ 170, 240, 185, 255 }, 1.40f);
                }
            }
        }
    }
}

// ============================================================================
// Main Per-Frame Update
// ============================================================================

PenaltyOutcome UpdatePenalty(PenaltyState* state, const PenaltyAssets* assets, float dt) {
    if (state == nullptr) return PENALTY_RUNNING;
    if (dt > 0.05f) dt = 0.05f;

    state->totalElapsed += dt;
    state->phaseTimer   += dt;

    if (IsKeyPressed(KEY_F1)) {
        state->showDebugOverlay = !state->showDebugOverlay;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (state->phase == PENALTY_PHASE_ACTIVE && state->currentView != VIEW_CELL) {
            SwitchView(state, assets, VIEW_CELL);
        } else {
            return PENALTY_EXIT_TO_MENU;
        }
    }

    // First-person mouse look parallax & flashlight target
    Vector2 mouse = GetMousePosition();
    state->beamPos = mouse;

    float normX = ClampF((mouse.x / (float)state->screenWidth) * 2.0f - 1.0f, -1.0f, 1.0f);
    float normY = ClampF((mouse.y / (float)state->screenHeight) * 2.0f - 1.0f, -1.0f, 1.0f);
    float targetOffX = -normX * 16.0f;
    float targetOffY = -normY * 9.0f;
    state->lookOffset.x = LerpF(state->lookOffset.x, targetOffX, ClampF(dt * 8.0f, 0.0f, 1.0f));
    state->lookOffset.y = LerpF(state->lookOffset.y, targetOffY, ClampF(dt * 8.0f, 0.0f, 1.0f));

    // Flicker & transient timers
    state->ambientFlicker = 0.95f + 0.05f * sinf(state->totalElapsed * 20.0f) * cosf(state->totalElapsed * 6.3f);
    if (state->flashCooldownTimer > 0.0f) state->flashCooldownTimer = ClampF(state->flashCooldownTimer - dt, 0.0f, state->config.flashCooldown);
    if (state->flashVisualTimer > 0.0f)   state->flashVisualTimer   = ClampF(state->flashVisualTimer - dt, 0.0f, state->flashVisualMax);
    if (state->flashGlareAlpha > 0.0f)    state->flashGlareAlpha    = ClampF(state->flashGlareAlpha - dt * 1.45f, 0.0f, 1.0f);
    if (state->audioCueTimer > 0.0f)      state->audioCueTimer      = ClampF(state->audioCueTimer - dt, 0.0f, 5.0f);

    if (state->screenShakeTimer > 0.0f) {
        state->screenShakeTimer = ClampF(state->screenShakeTimer - dt, 0.0f, 2.0f);
        state->currentShakeOffset.x = RandF(-state->screenShakeIntensity, state->screenShakeIntensity);
        state->currentShakeOffset.y = RandF(-state->screenShakeIntensity, state->screenShakeIntensity);
    } else {
        state->currentShakeOffset = Vector2{ 0.0f, 0.0f };
    }

    // View dash transition
    if (state->viewTransitionTimer > 0.0f) {
        float prev = state->viewTransitionTimer;
        state->viewTransitionTimer = ClampF(state->viewTransitionTimer - dt, 0.0f, state->viewTransitionMax);
        float mid = state->viewTransitionMax * 0.5f;
        if (prev > mid && state->viewTransitionTimer <= mid) {
            state->currentView = state->pendingView;
        }
    }

    // Update particles
    for (int i = 0; i < PENALTY_MAX_PARTICLES; ++i) {
        PenaltyParticle& p = state->particles[i];
        if (!p.active) continue;
        p.life -= dt;
        if (p.life <= 0.0f) {
            p.active = false;
            continue;
        }
        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
        p.vel.x *= (1.0f - dt * 3.2f);
        p.vel.y *= (1.0f - dt * 3.2f);
    }

    // ------------------------------------------------------------------------
    // Phase Machine
    // ------------------------------------------------------------------------
    switch (state->phase) {
        case PENALTY_PHASE_INTRO: {
            bool skip = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER);
            if (state->phaseTimer >= 2.3f || (skip && state->phaseTimer >= 0.35f)) {
                state->phase = PENALTY_PHASE_ACTIVE;
                state->phaseTimer = 0.0f;
            }
            break;
        }

        case PENALTY_PHASE_ACTIVE: {
            state->ambientLoopTimer -= dt;
            if (state->ambientLoopTimer <= 0.0f) {
                PlaySoundSafe(assets, assets->sfxAmbient, 0.28f, 0.50f);
                state->ambientLoopTimer = 5.8f;
            }

            state->shiftTimeRemaining -= dt;
            if (state->shiftTimeRemaining <= 0.0f) {
                state->shiftTimeRemaining = 0.0f;
                state->phase = PENALTY_PHASE_VICTORY;
                state->phaseTimer = 0.0f;
                state->currentView = VIEW_CELL;
                state->pendingView = VIEW_CELL;
                for (int i = 0; i < PENALTY_NUM_ENTRIES; ++i) {
                    state->threats[i].active = false;
                }
                PlaySoundSafe(assets, assets->sfxDawnChime, 0.90f, 0.50f);
                break;
            }

            // First-person dungeon navigation (WASD / Arrows / Clickable arches)
            bool navHandledByClick = false;
            if (state->viewTransitionTimer <= 0.02f) {
                if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT)) {
                    SwitchView(state, assets, (state->currentView == VIEW_LEFT_CORRIDOR) ? VIEW_CELL : VIEW_LEFT_CORRIDOR);
                } else if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) {
                    SwitchView(state, assets, (state->currentView == VIEW_IRON_GRATE) ? VIEW_CELL : VIEW_IRON_GRATE);
                } else if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) {
                    SwitchView(state, assets, (state->currentView == VIEW_RIGHT_CATACOMB) ? VIEW_CELL : VIEW_RIGHT_CATACOMB);
                } else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) {
                    if (state->currentView == VIEW_CELL) {
                        SwitchView(state, assets, VIEW_REAR_ALCOVE);
                    } else {
                        SwitchView(state, assets, VIEW_CELL);
                    }
                } else if (IsKeyPressed(KEY_Q) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                    if (state->currentView != VIEW_CELL) {
                        SwitchView(state, assets, VIEW_CELL);
                    }
                }

                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    if (state->currentView == VIEW_CELL) {
                        for (int e = 0; e < PENALTY_NUM_ENTRIES; ++e) {
                            Rectangle zone = GetCellHotspot(e, state->screenWidth, state->screenHeight);
                            if (CheckCollisionPointRec(mouse, zone)) {
                                SwitchView(state, assets, EntryToView(e));
                                navHandledByClick = true;
                                break;
                            }
                        }
                    } else {
                        Rectangle backBar = { state->screenWidth * 0.26f, state->screenHeight * 0.87f,
                                              state->screenWidth * 0.48f, state->screenHeight * 0.10f };
                        if (CheckCollisionPointRec(mouse, backBar)) {
                            SwitchView(state, assets, VIEW_CELL);
                            navHandledByClick = true;
                        }
                    }
                }
            }

            if (IsKeyPressed(KEY_SPACE) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !navHandledByClick)) {
                TriggerBurstFlash(state, assets);
            }

            // Spawn & advance threats
            state->nextSpawnTimer -= dt;
            if (state->nextSpawnTimer <= 0.0f) {
                TrySpawnThreat(state, assets);
                float lateBoost = (state->shiftTimeRemaining < state->config.shiftDuration * 0.28f) ? 0.88f : 1.0f;
                state->nextSpawnTimer = RandF(state->config.spawnCooldownMin, state->config.spawnCooldownMax) * lateBoost;
            }

            float maxDanger = 0.0f;
            for (int i = 0; i < PENALTY_NUM_ENTRIES; ++i) {
                GuiltThreat& t = state->threats[i];
                if (!t.active) continue;

                t.timer += dt;

                if (t.status == THREAT_APPROACHING) {
                    float progress = ClampF(t.timer / t.breakInDuration, 0.0f, 1.0f);
                    if (progress > maxDanger) maxDanger = progress;

                    if (!t.midCuePlayed && progress >= 0.45f) {
                        t.midCuePlayed = true;
                        PlayEntryApproachCue(state, assets, i, 0.65f);
                    }

                    if (progress >= 0.72f) {
                        t.breathRepeatTimer -= dt;
                        if (!t.breathCuePlayed || t.breathRepeatTimer <= 0.0f) {
                            t.breathCuePlayed = true;
                            t.breathRepeatTimer = 1.75f;
                            float pan = GetEntryAudioPan(i, state->currentView);
                            bool lookingHere = (EntryToView(i) == state->currentView);
                            float vol = lookingHere ? 0.95f : 0.65f;
                            PlaySoundSafe(assets, assets->sfxBreathing, vol, pan, RandF(0.92f, 1.05f));

                            char msg[64];
                            std::snprintf(msg, sizeof(msg), "[HEAVY BREATHING AT %s — FLASH IT!]", GetEntryShortName(i));
                            SetAudioCueBanner(state, msg, Color{ 245, 78, 78, 255 }, 1.65f);
                        }
                    }

                    if (progress >= 1.0f) {
                        state->phase                = PENALTY_PHASE_JUMPSCARE;
                        state->phaseTimer           = 0.0f;
                        state->jumpscareVariant     = t.variant;
                        state->jumpscareEntry       = i;
                        state->screenShakeTimer     = 1.45f;
                        state->screenShakeIntensity = 28.0f;
                        PlaySoundSafe(assets, assets->sfxJumpscare, 0.98f, 0.50f);
                        break;
                    }
                } else if (t.status == THREAT_REPELLED) {
                    if (t.timer >= t.repelDuration) {
                        t.active = false;
                        t.status = THREAT_INACTIVE;
                    }
                }
            }

            if (state->phase == PENALTY_PHASE_ACTIVE && maxDanger > 0.45f) {
                state->heartbeatTimer -= dt;
                if (state->heartbeatTimer <= 0.0f) {
                    float tNorm = ClampF((maxDanger - 0.45f) / 0.55f, 0.0f, 1.0f);
                    state->heartbeatTimer = LerpF(0.98f, 0.36f, tNorm);
                    PlaySoundSafe(assets, assets->sfxHeartbeat, 0.25f + 0.48f * tNorm, 0.50f);
                }
            }
            break;
        }

        case PENALTY_PHASE_JUMPSCARE: {
            if (state->phaseTimer >= 1.45f) {
                state->phase = PENALTY_PHASE_RETRY;
                state->phaseTimer = 0.0f;
            }
            break;
        }

        case PENALTY_PHASE_RETRY: {
            if (state->phaseTimer >= 0.40f &&
                (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER) ||
                 IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
                ResetPenalty(state, state->config.level);
            }
            break;
        }

        case PENALTY_PHASE_VICTORY: {
            if (state->phaseTimer >= 0.90f &&
                (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) ||
                 IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
                return PENALTY_SURVIVED;
            }
            break;
        }
    }

    return PENALTY_RUNNING;
}

// ============================================================================
// Offscreen 2D First-Person Darkness & Flashlight Mask (BEFORE BeginDrawing)
// ============================================================================

void RenderPenaltyLightMask(const PenaltyState* state) {
    if (state == nullptr || !state->lightMaskLoaded) return;

    float flashRatio = (state->flashVisualMax > 0.0f) ? (state->flashVisualTimer / state->flashVisualMax) : 0.0f;
    float flashCurve = flashRatio * flashRatio;

    // Lighter ambient dungeon visibility so stone corridors & silhouettes stay readable
    // while keeping strong horror atmosphere
    unsigned char ambR = (state->currentView == VIEW_CELL) ? 68 : 40;
    unsigned char ambG = (state->currentView == VIEW_CELL) ? 65 : 38;
    unsigned char ambB = (state->currentView == VIEW_CELL) ? 78 : 50;

    if (state->phase == PENALTY_PHASE_VICTORY) {
        float dawn = ClampF(state->phaseTimer / 1.5f, 0.0f, 1.0f);
        ambR = (unsigned char)LerpF((float)ambR, 238.0f, dawn);
        ambG = (unsigned char)LerpF((float)ambG, 218.0f, dawn);
        ambB = (unsigned char)LerpF((float)ambB, 192.0f, dawn);
    } else if (flashCurve > 0.01f) {
        ambR = (unsigned char)ClampF((float)ambR + 70.0f * flashCurve, 0.0f, 255.0f);
        ambG = (unsigned char)ClampF((float)ambG + 65.0f * flashCurve, 0.0f, 255.0f);
        ambB = (unsigned char)ClampF((float)ambB + 58.0f * flashCurve, 0.0f, 255.0f);
    }

    BeginTextureMode(state->lightMask);
        ClearBackground(Color{ ambR, ambG, ambB, 255 });

        BeginBlendMode(BLEND_ADDITIVE);
            Vector2 aim = {
                state->beamPos.x + state->currentShakeOffset.x,
                state->beamPos.y + state->currentShakeOffset.y
            };

            // 1. Wide always-on flashlight beam following the mouse
            float dimScale = (state->flashCooldownTimer > 0.0f ? 0.72f : 0.94f) * state->ambientFlicker;
            DrawRadialGlow(aim, state->config.dimBeamRadius * 1.28f,
                           Color{ (unsigned char)(165 * dimScale), (unsigned char)(155 * dimScale), (unsigned char)(126 * dimScale), 255 },
                           Color{ 0, 0, 0, 0 });
            DrawRadialGlow(aim, state->config.dimBeamRadius * 0.65f,
                           Color{ (unsigned char)(135 * dimScale), (unsigned char)(128 * dimScale), (unsigned char)(105 * dimScale), 255 },
                           Color{ 0, 0, 0, 0 });

            // 2. Massive high-intensity BURST-FLASH illumination bloom
            if (flashRatio > 0.005f) {
                float rOuter = state->config.burstBeamRadius * (0.92f + 0.24f * flashRatio);
                float rInner = rOuter * 0.60f;
                DrawRadialGlow(aim, rOuter,
                               Color{ (unsigned char)(250 * flashRatio), (unsigned char)(242 * flashRatio), (unsigned char)(220 * flashRatio), 255 },
                               Color{ 0, 0, 0, 0 });
                DrawRadialGlow(aim, rInner,
                               Color{ (unsigned char)(255 * flashCurve), (unsigned char)(252 * flashCurve), (unsigned char)(242 * flashCurve), 255 },
                               Color{ 0, 0, 0, 0 });
            }
        EndBlendMode();
    EndTextureMode();
}

// ============================================================================
// Scene, Monster, Telegraphs & HUD Rendering (INSIDE BeginDrawing)
// ============================================================================

static void DrawSceneBackground(const PenaltyState* state, const PenaltyAssets* assets) {
    const float sw = (float)state->screenWidth;
    const float sh = (float)state->screenHeight;
    int v = (int)state->currentView;

    const float padX = 34.0f;
    const float padY = 22.0f;
    Rectangle dst = {
        -padX + state->lookOffset.x + state->currentShakeOffset.x,
        -padY + state->lookOffset.y + state->currentShakeOffset.y,
        sw + padX * 2.0f,
        sh + padY * 2.0f
    };

    if (assets != nullptr && assets->hasViewTexture[v]) {
        Texture2D tex = assets->viewTextures[v];
        Rectangle src = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
        DrawTexturePro(tex, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
    } else {
        ClearBackground(Color{ 28, 28, 34, 255 });
        DrawRectangleLinesEx(Rectangle{ sw * 0.25f, sh * 0.15f, sw * 0.50f, sh * 0.70f }, 4.0f, Color{ 78, 72, 70, 255 });
    }
}

static void DrawCurrentViewMonster(const PenaltyState* state, const PenaltyAssets* assets) {
    if (state->currentView == VIEW_CELL) {
        // Subtle peering silhouette inside dungeon arches / grate when a threat gets close
        for (int e = 0; e < 3; ++e) {
            const GuiltThreat& t = state->threats[e];
            if (!t.active || t.status != THREAT_APPROACHING) continue;
            float prog = ClampF(t.timer / t.breakInDuration, 0.0f, 1.0f);
            if (prog < 0.35f) continue;

            float vis = ClampF((prog - 0.35f) / 0.65f, 0.0f, 1.0f);
            Rectangle zone = GetCellHotspot(e, state->screenWidth, state->screenHeight);
            Vector2 eyeCenter = {
                zone.x + zone.width * (e == 0 ? 0.62f : (e == 2 ? 0.38f : 0.50f)) + state->lookOffset.x,
                zone.y + zone.height * 0.44f + state->lookOffset.y
            };
            if (assets != nullptr && assets->hasFaceTexture[t.variant]) {
                Texture2D tex = assets->faceTextures[t.variant];
                float sz = LerpF(78.0f, 138.0f, vis);
                Rectangle src = { 0, 0, (float)tex.width, (float)tex.height };
                Rectangle dst = { eyeCenter.x, eyeCenter.y, sz, sz };
                DrawTexturePro(tex, src, dst, Vector2{ sz * 0.5f, sz * 0.5f }, 0.0f,
                               ScaleAlpha(Color{ 160, 150, 150, 255 }, vis * 0.90f));
            }
        }
        return;
    }

    int entryIdx = (int)state->currentView - 1;
    if (entryIdx < 0 || entryIdx >= PENALTY_NUM_ENTRIES) return;
    const GuiltThreat& t = state->threats[entryIdx];
    if (!t.active) return;

    float progress = 0.0f;
    float alpha = 1.0f;
    bool repelled = (t.status == THREAT_REPELLED);

    if (!repelled) {
        progress = ClampF(t.timer / t.breakInDuration, 0.0f, 1.0f);
        alpha = ClampF(0.40f + progress * 0.60f, 0.0f, 1.0f);
    } else {
        float rt = ClampF(t.timer / t.repelDuration, 0.0f, 1.0f);
        progress = ClampF(0.75f * (1.0f - rt), 0.0f, 1.0f);
        alpha = 1.0f - rt;
    }

    float size = 200.0f;
    Vector2 pos = GetMonsterScreenPos(state, entryIdx, progress, &size);

    float jitterMag = repelled ? 14.0f : (1.5f + progress * 4.2f);
    pos.x += sinf(state->totalElapsed * 38.0f + t.jitterSeed) * jitterMag;
    pos.y += cosf(state->totalElapsed * 47.0f + t.jitterSeed) * (jitterMag * 0.65f);

    if (assets != nullptr && assets->hasFaceTexture[t.variant]) {
        Texture2D tex = assets->faceTextures[t.variant];
        Rectangle src = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
        Rectangle dst = { pos.x, pos.y, size, size };
        Color tint = repelled
            ? ScaleAlpha(Color{ 255, 252, 230, 255 }, alpha)
            : ScaleAlpha(Color{ 240, 234, 234, 255 }, alpha);
        DrawTexturePro(tex, src, dst, Vector2{ size * 0.5f, size * 0.5f }, 0.0f, tint);
    } else {
        DrawCircleV(pos, size * 0.35f, ScaleAlpha(RAYWHITE, alpha));
        DrawCircleV(Vector2{ pos.x - size * 0.12f, pos.y - size * 0.08f }, size * 0.06f, RED);
        DrawCircleV(Vector2{ pos.x + size * 0.12f, pos.y - size * 0.08f }, size * 0.06f, RED);
    }
}

// Draws eerie red eye glints & directional screen-edge cues ABOVE the darkness mask.
static void DrawEmissiveAndDirectionalCues(const PenaltyState* state) {
    if (state->phase != PENALTY_PHASE_ACTIVE) return;
    const int sw = state->screenWidth;
    const int sh = state->screenHeight;

    for (int i = 0; i < PENALTY_NUM_ENTRIES; ++i) {
        const GuiltThreat& t = state->threats[i];
        if (!t.active || t.status != THREAT_APPROACHING) continue;

        float prog = ClampF(t.timer / t.breakInDuration, 0.0f, 1.0f);
        float pulseFreq = LerpF(4.0f, 14.0f, prog);
        float pulse = 0.45f + 0.55f * (0.5f + 0.5f * sinf(state->totalElapsed * pulseFreq + t.jitterSeed));

        // Glowing crimson pinprick eyes visible when looking down the threatened passage
        if (EntryToView(i) == state->currentView && prog > 0.25f) {
            float size = 200.0f;
            Vector2 pos = GetMonsterScreenPos(state, i, prog, &size);
            float eyeAlpha = ClampF((prog - 0.25f) / 0.45f, 0.0f, 1.0f) * 0.88f;
            Color glint = ScaleAlpha(Color{ 255, 48, 48, 255 }, eyeAlpha);
            DrawCircleV(Vector2{ pos.x - size * 0.11f, pos.y - size * 0.07f }, 3.2f + prog * 3.0f, glint);
            DrawCircleV(Vector2{ pos.x + size * 0.11f, pos.y - size * 0.07f }, 3.2f + prog * 3.0f, glint);
        }

        // Directional edge cue (visible earlier for clearer readability)
        Color edgeCol = (prog < 0.62f)
            ? Color{ 225, 175, 95, (unsigned char)(140.0f * pulse * (0.45f + prog * 0.55f)) }
            : Color{ 238, 48, 48,  (unsigned char)(225.0f * pulse) };

        if (i == 0 && state->currentView != VIEW_LEFT_CORRIDOR) {
            DrawRectangleGradientH(0, 62, 58, sh - 120, edgeCol, Color{ 0, 0, 0, 0 });
            if (prog > 0.28f) DrawText("< [A]", 14, sh / 2 - 12, 20, edgeCol);
        } else if (i == 2 && state->currentView != VIEW_RIGHT_CATACOMB) {
            DrawRectangleGradientH(sw - 58, 62, 58, sh - 120, Color{ 0, 0, 0, 0 }, edgeCol);
            if (prog > 0.28f) DrawText("[D] >", sw - 68, sh / 2 - 12, 20, edgeCol);
        } else if (i == 1 && state->currentView != VIEW_IRON_GRATE) {
            DrawRectangleGradientV(sw / 3, 58, sw / 3, 44, edgeCol, Color{ 0, 0, 0, 0 });
            if (prog > 0.28f) {
                const char* wTxt = "^ [W] IRON GRATE ^";
                DrawText(wTxt, (sw - MeasureText(wTxt, 18)) / 2, 66, 18, edgeCol);
            }
        } else if (i == 3 && state->currentView != VIEW_REAR_ALCOVE) {
            DrawRectangleGradientV(sw / 4, sh - 74, sw / 2, 74, Color{ 0, 0, 0, 0 }, edgeCol);
            if (prog > 0.26f) {
                const char* bTxt = "v [S] CHECK REAR ALCOVE v";
                DrawText(bTxt, (sw - MeasureText(bTxt, 18)) / 2, sh - 92, 18, edgeCol);
            }
        }
    }
}

static void DrawFirstPersonUI(const PenaltyState* state) {
    const int sw = state->screenWidth;
    const int sh = state->screenHeight;
    Vector2 mouse = GetMousePosition();

    if (state->phase == PENALTY_PHASE_ACTIVE && state->viewTransitionTimer <= 0.02f) {
        if (state->currentView == VIEW_CELL) {
            const char* labels[4] = {
                "[A] LEFT CORRIDOR",
                "[W] IRON GRATE",
                "[D] RIGHT CATACOMB",
                "[S] TURN TO REAR ALCOVE"
            };
            for (int e = 0; e < PENALTY_NUM_ENTRIES; ++e) {
                Rectangle z = GetCellHotspot(e, sw, sh);
                bool hovered = CheckCollisionPointRec(mouse, z);
                Color border = hovered ? Color{ 255, 232, 170, 220 } : Color{ 165, 155, 145, 85 };
                if (e == 3) {
                    DrawRectangleRec(z, hovered ? Color{ 45, 42, 46, 185 } : Color{ 18, 18, 24, 140 });
                    DrawRectangleLinesEx(z, 2.0f, border);
                    int tw = MeasureText(labels[e], 18);
                    DrawText(labels[e], (int)(z.x + (z.width - tw) * 0.5f), (int)(z.y + z.height * 0.34f), 18,
                             hovered ? Color{ 255, 240, 195, 255 } : Color{ 198, 192, 188, 210 });
                } else if (hovered) {
                    DrawRectangleLinesEx(z, 2.0f, border);
                    int tw = MeasureText(labels[e], 17);
                    DrawText(labels[e], (int)(z.x + (z.width - tw) * 0.5f), (int)(z.y + z.height - 32), 17, Color{ 255, 236, 180, 245 });
                }
            }
        } else {
            Rectangle backBar = { sw * 0.26f, sh * 0.87f, sw * 0.48f, sh * 0.10f };
            bool hovered = CheckCollisionPointRec(mouse, backBar);
            DrawRectangleRec(backBar, hovered ? Color{ 48, 44, 50, 195 } : Color{ 16, 16, 22, 145 });
            DrawRectangleLinesEx(backBar, 2.0f, hovered ? Color{ 255, 230, 170, 225 } : Color{ 140, 134, 130, 115 });
            const char* backTxt = "[S / RIGHT-CLICK]  STEP BACK TO DUNGEON CELL";
            int tw = MeasureText(backTxt, 18);
            DrawText(backTxt, (int)(backBar.x + (backBar.width - tw) * 0.5f), (int)(backBar.y + backBar.height * 0.34f),
                     18, hovered ? Color{ 255, 242, 200, 255 } : Color{ 200, 195, 195, 215 });
        }

        // Diegetic Flashlight Charge Reticle at cursor
        float charge = (state->config.flashCooldown > 0.0f)
            ? (1.0f - state->flashCooldownTimer / state->config.flashCooldown)
            : 1.0f;
        bool ready = (state->flashCooldownTimer <= 0.001f);
        Color ringCol = ready ? Color{ 255, 242, 190, 230 } : Color{ 215, 105, 75, 215 };
        DrawCircleLines((int)mouse.x, (int)mouse.y, 16.0f, Color{ 95, 95, 105, 120 });
        DrawRing(mouse, 14.0f, 17.5f, -90.0f, -90.0f + 360.0f * charge, 24, ringCol);
        DrawCircleV(mouse, ready ? 2.5f : 1.5f, ringCol);
    }

    // Top HUD Bar
    DrawRectangle(0, 0, sw, 56, Color{ 8, 8, 12, 215 });
    DrawLine(0, 56, sw, 56, Color{ 82, 54, 56, 195 });

    const char* tierTag = (state->config.level <= 2) ? "EARLY"
                        : (state->config.level <= 4) ? "MID" : "LATE";
    DrawText(TextFormat("NIGHT %d (%s)  |  %s", state->config.level, tierTag, GetViewName(state->currentView)),
             18, 18, 19, Color{ 225, 218, 212, 255 });

    // Center: Night Clock (12:00 AM -> 6:00 AM) + countdown bar
    float elapsedFrac = ClampF(1.0f - (state->shiftTimeRemaining / state->config.shiftDuration), 0.0f, 1.0f);
    int hour = (int)(elapsedFrac * 6.0f);
    int displayHour = (hour == 0) ? 12 : hour;
    const char* clockTxt = TextFormat("%d:00 AM   (%.1fs)", displayHour, state->shiftTimeRemaining);
    int cw = MeasureText(clockTxt, 23);
    DrawText(clockTxt, (sw - cw) / 2, 8, 23, Color{ 255, 232, 180, 255 });

    int barW = 220;
    int barX = (sw - barW) / 2;
    DrawRectangle(barX, 38, barW, 8, Color{ 34, 32, 40, 255 });
    DrawRectangle(barX, 38, (int)((float)barW * elapsedFrac), 8, Color{ 218, 168, 95, 255 });
    DrawRectangleLines(barX, 38, barW, 8, Color{ 110, 96, 86, 195 });

    // Right: Repelled count + Flash readiness
    const char* repTxt = TextFormat("REPELLED: %d", state->facesRepelled);
    DrawText(repTxt, sw - MeasureText(repTxt, 19) - 20, 8, 19, Color{ 218, 215, 215, 255 });

    bool flashReady = (state->flashCooldownTimer <= 0.001f);
    const char* flTxt = flashReady ? "FLASH READY [CLICK / SPACE]" : "RECHARGING FLASH...";
    Color flCol = flashReady ? Color{ 255, 236, 165, 255 } : Color{ 220, 110, 80, 255 };
    DrawText(flTxt, sw - MeasureText(flTxt, 14) - 20, 34, 14, flCol);

    // Audio Cue Subtitle Banner
    if (state->audioCueTimer > 0.01f && state->phase == PENALTY_PHASE_ACTIVE) {
        float a = ClampF(state->audioCueTimer / 0.45f, 0.0f, 1.0f);
        int tw = MeasureText(state->audioCueText, 18);
        int bx = (sw - tw) / 2 - 16;
        int by = 66;
        DrawRectangle(bx, by, tw + 32, 30, ScaleAlpha(Color{ 10, 10, 14, 195 }, a));
        DrawRectangleLines(bx, by, tw + 32, 30, ScaleAlpha(state->audioCueColor, a * 0.78f));
        DrawText(state->audioCueText, (sw - tw) / 2, by + 6, 18, ScaleAlpha(state->audioCueColor, a));
    }

    const char* hint = "A: Left Corridor  |  W: Iron Grate  |  D: Right Catacomb  |  S: Rear Alcove / Back  |  CLICK / SPACE: Burst-Flash  |  F1: Debug";
    DrawText(hint, (sw - MeasureText(hint, 13)) / 2, sh - 18, 13, Color{ 150, 148, 155, 185 });
}

static void DrawDebugOverlay(const PenaltyState* state) {
    if (!state->showDebugOverlay) return;

    DrawRectangle(16, 102, 330, 175, Color{ 8, 12, 16, 215 });
    DrawRectangleLines(16, 102, 330, 175, Color{ 90, 255, 145, 190 });
    DrawText(TextFormat("DEBUG (F1) - Level %d | Max Threats: %d", state->config.level, state->config.maxConcurrentThreats),
             26, 110, 14, GREEN);

    for (int i = 0; i < PENALTY_NUM_ENTRIES; ++i) {
        const GuiltThreat& t = state->threats[i];
        int y = 136 + i * 24;
        if (!t.active) {
            DrawText(TextFormat("%-14s : clear", GetEntryShortName(i)), 26, y, 14, Color{ 140, 150, 155, 220 });
        } else if (t.status == THREAT_APPROACHING) {
            float rem = t.breakInDuration - t.timer;
            int pct = (int)(ClampF(t.timer / t.breakInDuration, 0.0f, 1.0f) * 100.0f);
            Color c = (pct >= 70) ? RED : YELLOW;
            DrawText(TextFormat("%-14s : %3d%% (%.1fs left)", GetEntryShortName(i), pct, rem), 26, y, 14, c);
        } else {
            DrawText(TextFormat("%-14s : REPELLED!", GetEntryShortName(i)), 26, y, 14, SKYBLUE);
        }
    }
    DrawText(TextFormat("Next spawn: %.2fs | Beam R: %.0f / %.0f",
                        state->nextSpawnTimer, state->config.dimBeamRadius, state->config.burstBeamRadius),
             26, 240, 13, RAYWHITE);
}

static void DrawPhaseOverlays(const PenaltyState* state, const PenaltyAssets* assets) {
    const int sw = state->screenWidth;
    const int sh = state->screenHeight;

    if (state->viewTransitionTimer > 0.001f && state->phase == PENALTY_PHASE_ACTIVE) {
        float half = state->viewTransitionMax * 0.5f;
        float distFromPeak = fabsf(state->viewTransitionTimer - half) / half;
        float blinkAlpha = ClampF(1.0f - distFromPeak, 0.0f, 1.0f) * 0.88f;
        DrawRectangle(0, 0, sw, sh, ScaleAlpha(BLACK, blinkAlpha));
    }

    if (state->phase == PENALTY_PHASE_INTRO) {
        float fade = (state->phaseTimer > 1.80f) ? ClampF(1.0f - (state->phaseTimer - 1.80f) / 0.50f, 0.0f, 1.0f) : 1.0f;
        DrawRectangle(0, 0, sw, sh, ScaleAlpha(Color{ 6, 5, 8, 228 }, fade));

        const char* title = "THE CONFESSOR CASTS YOU INTO THE DUNGEON";
        const char* sub1  = TextFormat("NIGHT WATCH PENALTY  -  LEVEL %d  (12:00 AM -> 6:00 AM)", state->config.level);
        const char* sub2  = "Listen for footsteps, chains & breathing. Check [A] Left, [W] Grate, [D] Right, [S] Rear.";
        const char* sub3  = "Aim your wide flashlight beam and CLICK / SPACE to burst-flash intruders away!";

        DrawText(title, (sw - MeasureText(title, 34)) / 2, sh / 2 - 82, 34, ScaleAlpha(Color{ 230, 58, 58, 255 }, fade));
        DrawText(sub1,  (sw - MeasureText(sub1, 22)) / 2,  sh / 2 - 28, 22, ScaleAlpha(Color{ 245, 226, 185, 255 }, fade));
        DrawText(sub2,  (sw - MeasureText(sub2, 18)) / 2,  sh / 2 + 16, 18, ScaleAlpha(Color{ 205, 202, 200, 255 }, fade));
        DrawText(sub3,  (sw - MeasureText(sub3, 18)) / 2,  sh / 2 + 46, 18, ScaleAlpha(Color{ 255, 232, 165, 255 }, fade));
    } else if (state->phase == PENALTY_PHASE_JUMPSCARE) {
        bool strobe = ((int)(state->phaseTimer * 28.0f) % 2 == 0);
        DrawRectangle(0, 0, sw, sh, strobe ? Color{ 130, 10, 14, 255 } : Color{ 8, 5, 8, 255 });

        float lunge = ClampF(state->phaseTimer / 0.24f, 0.0f, 1.0f);
        float scale = LerpF(0.65f, 1.22f, lunge);
        float drawW = (float)sw * scale;
        float drawH = (float)sh * scale;
        float ox = ((float)sw - drawW) * 0.5f + state->currentShakeOffset.x * 1.4f;
        float oy = ((float)sh - drawH) * 0.5f + state->currentShakeOffset.y * 1.4f;

        if (assets != nullptr && assets->hasJumpscareTexture) {
            Texture2D tex = assets->jumpscareTexture;
            Rectangle src = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
            Rectangle dst = { ox, oy, drawW, drawH };
            DrawTexturePro(tex, src, dst, Vector2{ 0.0f, 0.0f }, RandF(-3.5f, 3.5f), WHITE);
        } else if (assets != nullptr && assets->hasFaceTexture[state->jumpscareVariant]) {
            Texture2D tex = assets->faceTextures[state->jumpscareVariant];
            float sz = (float)sh * scale;
            Rectangle src = { 0, 0, (float)tex.width, (float)tex.height };
            Rectangle dst = { sw * 0.5f + state->currentShakeOffset.x, sh * 0.5f + state->currentShakeOffset.y, sz, sz };
            DrawTexturePro(tex, src, dst, Vector2{ sz * 0.5f, sz * 0.5f }, RandF(-5.0f, 5.0f), WHITE);
        }

        for (int s = 0; s < 6; ++s) {
            int gy = GetRandomValue(0, sh);
            int gh = GetRandomValue(4, 18);
            DrawRectangle(0, gy, sw, gh, strobe ? Color{ 255, 30, 30, 95 } : Color{ 0, 0, 0, 140 });
        }
    } else if (state->phase == PENALTY_PHASE_RETRY) {
        DrawRectangle(0, 0, sw, sh, Color{ 12, 4, 6, 236 });

        const char* title = "YOUR SINS CONSUMED YOU";
        const char* cause = TextFormat("Ambushed from: %s", GetEntryShortName(state->jumpscareEntry));
        const char* stats = TextFormat("Time Left: %.1fs   |   Faces Repelled: %d   |   Attempt #%d",
                                       state->shiftTimeRemaining, state->facesRepelled, state->attemptCount);
        const char* retry = "[R / CLICK / SPACE]  RETRY DUNGEON WATCH";
        const char* esc   = "[ESC]  BACK TO MENU";

        DrawText(title, (sw - MeasureText(title, 46)) / 2, sh / 2 - 96, 46, Color{ 235, 52, 52, 255 });
        DrawText(cause, (sw - MeasureText(cause, 22)) / 2, sh / 2 - 36, 22, Color{ 235, 160, 140, 255 });
        DrawText(stats, (sw - MeasureText(stats, 19)) / 2, sh / 2 + 2,  19, Color{ 210, 198, 198, 255 });
        DrawText(retry, (sw - MeasureText(retry, 24)) / 2, sh / 2 + 54, 24, Color{ 255, 236, 182, 255 });
        DrawText(esc,   (sw - MeasureText(esc, 16)) / 2,   sh / 2 + 96, 16, Color{ 155, 145, 150, 220 });
    } else if (state->phase == PENALTY_PHASE_VICTORY) {
        float a = ClampF(state->phaseTimer / 0.80f, 0.0f, 1.0f);
        DrawRectangle(0, 0, sw, sh, ScaleAlpha(Color{ 18, 18, 22, 170 }, a));

        const char* clock = "6:00 AM";
        const char* title = "DAWN REACHES THE DUNGEON - SURVIVED";
        const char* stats = TextFormat("Level %d Cleared   |   Faces Repelled: %d   |   Flashes Used: %d",
                                       state->config.level, state->facesRepelled, state->flashesFired);
        const char* cont  = "[ENTER / CLICK / SPACE]  ADVANCE TO NEXT LEVEL";

        DrawText(clock, (sw - MeasureText(clock, 64)) / 2, sh / 2 - 118, 64, ScaleAlpha(Color{ 255, 236, 170, 255 }, a));
        DrawText(title, (sw - MeasureText(title, 30)) / 2, sh / 2 - 38,  30, ScaleAlpha(Color{ 235, 228, 218, 255 }, a));
        DrawText(stats, (sw - MeasureText(stats, 20)) / 2, sh / 2 + 12,  20, ScaleAlpha(Color{ 210, 210, 208, 255 }, a));
        DrawText(cont,  (sw - MeasureText(cont, 22)) / 2,  sh / 2 + 64,  22, ScaleAlpha(Color{ 180, 242, 195, 255 }, a));
    }
}

void DrawPenalty(const PenaltyState* state, const PenaltyAssets* assets) {
    if (state == nullptr) return;

    DrawSceneBackground(state, assets);
    DrawCurrentViewMonster(state, assets);

    for (int i = 0; i < PENALTY_MAX_PARTICLES; ++i) {
        const PenaltyParticle& p = state->particles[i];
        if (!p.active) continue;
        float a = ClampF(p.life / p.maxLife, 0.0f, 1.0f);
        DrawCircleV(p.pos, p.size * a, ScaleAlpha(p.color, a));
    }

    if (state->lightMaskLoaded) {
        BeginBlendMode(BLEND_MULTIPLIED);
            Rectangle src = { 0.0f, 0.0f, (float)state->lightMask.texture.width, -(float)state->lightMask.texture.height };
            DrawTextureRec(state->lightMask.texture, src, Vector2{ 0.0f, 0.0f }, WHITE);
        EndBlendMode();
    }

    if (state->flashGlareAlpha > 0.005f && state->phase == PENALTY_PHASE_ACTIVE) {
        DrawRectangle(0, 0, state->screenWidth, state->screenHeight,
                      ScaleAlpha(Color{ 255, 248, 225, 255 }, state->flashGlareAlpha));
    }

    DrawEmissiveAndDirectionalCues(state);
    DrawFirstPersonUI(state);
    DrawDebugOverlay(state);
    DrawPhaseOverlays(state, assets);
}
