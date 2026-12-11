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

// Entry index mapping: 0 = Left Hall, 1 = Closet, 2 = Right Hall, 3 = Bed
static RoomView EntryToView(int entryIndex) {
    switch (entryIndex) {
        case 0: return VIEW_LEFT_HALL;
        case 1: return VIEW_CLOSET;
        case 2: return VIEW_RIGHT_HALL;
        default: return VIEW_BED;
    }
}

static const char* GetViewName(RoomView view) {
    switch (view) {
        case VIEW_BEDROOM:    return "BEDROOM (CENTER)";
        case VIEW_LEFT_HALL:  return "LEFT HALLWAY";
        case VIEW_CLOSET:     return "CENTER CLOSET";
        case VIEW_RIGHT_HALL: return "RIGHT CORRIDOR";
        case VIEW_BED:        return "BED (BEHIND YOU)";
        default:              return "DARK ROOM";
    }
}

static const char* GetEntryShortName(int entryIndex) {
    switch (entryIndex) {
        case 0: return "LEFT HALL";
        case 1: return "CLOSET";
        case 2: return "RIGHT HALL";
        default: return "BED";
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
            SetTextureFilter(tex, TEXTURE_FILTER_POINT); // Keep horror pixel art razor-sharp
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

static void SetAudioCueBanner(PenaltyState* state, const char* msg, Color col, float duration = 1.75f) {
    std::snprintf(state->audioCueText, sizeof(state->audioCueText), "%s", msg);
    state->audioCueColor = col;
    state->audioCueTimer = duration;
}

// ============================================================================
// Level Difficulty Scaling (Early / Mid / Late Tiers from Rythm Hell GDD)
// ============================================================================

PenaltyConfig GetPenaltyConfigForLevel(int level) {
    if (level < 1) level = 1;
    int tier = level - 1;
    if (tier > 6) tier = 6;

    PenaltyConfig cfg = {};
    cfg.level                = level;
    cfg.shiftDuration        = 28.0f + (float)tier * 3.5f;              // 28s -> 49s (12AM..6AM)
    cfg.maxConcurrentThreats = (level <= 2) ? 1 : ((level <= 4) ? 2 : 3);
    cfg.spawnCooldownMin     = ClampF(2.8f - tier * 0.28f, 1.15f, 2.8f);
    cfg.spawnCooldownMax     = ClampF(4.1f - tier * 0.34f, 1.95f, 4.1f);
    cfg.breakInDurationMin   = ClampF(7.2f - tier * 0.55f, 3.9f, 7.2f);
    cfg.breakInDurationMax   = ClampF(9.0f - tier * 0.60f, 5.2f, 9.0f);
    cfg.flashCooldown        = ClampF(0.75f - tier * 0.035f, 0.52f, 0.75f);
    cfg.dimBeamRadius        = 175.0f;
    cfg.burstBeamRadius      = 360.0f;
    return cfg;
}

// ============================================================================
// Asset Loading & Cleanup
// ============================================================================

void LoadPenaltyAssets(PenaltyAssets* assets) {
    if (assets == nullptr) return;
    std::memset(assets, 0, sizeof(PenaltyAssets));

    // Pixel-art first-person room & vantage point scenes
    assets->viewTextures[VIEW_BEDROOM]    = LoadPixelTexture("assets/bedroom_center.png", &assets->hasViewTexture[VIEW_BEDROOM]);
    assets->viewTextures[VIEW_LEFT_HALL]  = LoadPixelTexture("assets/hallway_left.png",   &assets->hasViewTexture[VIEW_LEFT_HALL]);
    assets->viewTextures[VIEW_CLOSET]     = LoadPixelTexture("assets/closet_view.png",    &assets->hasViewTexture[VIEW_CLOSET]);
    assets->viewTextures[VIEW_RIGHT_HALL] = LoadPixelTexture("assets/hallway_right.png",  &assets->hasViewTexture[VIEW_RIGHT_HALL]);
    assets->viewTextures[VIEW_BED]        = LoadPixelTexture("assets/bed_view.png",       &assets->hasViewTexture[VIEW_BED]);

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
    state->currentView         = VIEW_BEDROOM;
    state->pendingView         = VIEW_BEDROOM;
    state->viewTransitionTimer = 0.0f;
    state->viewTransitionMax   = 0.16f;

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
    state->flashVisualMax      = 0.28f;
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

    state->nextSpawnTimer = 1.6f;
}

void CleanupPenalty(PenaltyState* state) {
    if (state == nullptr) return;
    if (state->lightMaskLoaded) {
        UnloadRenderTexture(state->lightMask);
        state->lightMaskLoaded = false;
    }
}

// ============================================================================
// First-Person Monster Anchor Positions & Interactive Bedroom Zones
// ============================================================================

// Computes where a monster appears on screen inside its entry point view as it approaches (progress 0..1).
static Vector2 GetMonsterScreenPos(const PenaltyState* state, int entryIndex, float progress, float* outSize) {
    const float sw = (float)state->screenWidth;
    const float sh = (float)state->screenHeight;
    float p = ClampF(progress, 0.0f, 1.0f);
    // Ease-in perspective growth (small in deep darkness -> looming huge right at your face!)
    float depthCurve = p * p * 0.45f + p * 0.55f;

    Vector2 pos = { sw * 0.5f, sh * 0.5f };
    float size = LerpF(130.0f, 520.0f, depthCurve);

    switch (entryIndex) {
        case 0: // Left Hallway: emerges from vanishing point center-right down the hall
            pos.x = LerpF(sw * 0.62f, sw * 0.52f, depthCurve);
            pos.y = LerpF(sh * 0.47f, sh * 0.54f, depthCurve);
            size  = LerpF(125.0f, 520.0f, depthCurve);
            break;
        case 1: // Center Closet: peers right out of the dark vertical central crack
            pos.x = sw * 0.50f;
            pos.y = LerpF(sh * 0.46f, sh * 0.52f, depthCurve);
            size  = LerpF(150.0f, 500.0f, depthCurve);
            break;
        case 2: // Right Corridor: emerges from left-center corridor vanishing darkness
            pos.x = LerpF(sw * 0.30f, sw * 0.48f, depthCurve);
            pos.y = LerpF(sh * 0.48f, sh * 0.54f, depthCurve);
            size  = LerpF(125.0f, 520.0f, depthCurve);
            break;
        case 3: // Bed Behind You: rises ominously from the dark headboard/shadows behind bed
            pos.x = LerpF(sw * 0.52f, sw * 0.50f, depthCurve);
            pos.y = LerpF(sh * 0.42f, sh * 0.50f, depthCurve);
            size  = LerpF(150.0f, 530.0f, depthCurve);
            break;
    }

    pos.x += state->lookOffset.x + state->currentShakeOffset.x;
    pos.y += state->lookOffset.y + state->currentShakeOffset.y;

    if (outSize != nullptr) *outSize = size;
    return pos;
}

static Rectangle GetBedroomHotspot(int entryIndex, int sw, int sh) {
    switch (entryIndex) {
        case 0: return Rectangle{ sw * 0.06f, sh * 0.14f, sw * 0.19f, sh * 0.72f }; // Left door
        case 1: return Rectangle{ sw * 0.38f, sh * 0.24f, sw * 0.24f, sh * 0.56f }; // Center closet
        case 2: return Rectangle{ sw * 0.75f, sh * 0.14f, sw * 0.19f, sh * 0.72f }; // Right door
        default: return Rectangle{ sw * 0.26f, sh * 0.87f, sw * 0.48f, sh * 0.10f }; // Turn around to Bed bar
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
            PlaySoundSafe(assets, assets->sfxFootsteps, 0.55f + 0.35f * intensity, pan, RandF(0.92f, 1.05f));
            SetAudioCueBanner(state, "[Footsteps creaking in the LEFT HALLWAY...]", Color{ 230, 175, 110, 255 });
            break;
        case 1:
            PlaySoundSafe(assets, assets->sfxClosetRattle, 0.55f + 0.35f * intensity, pan, RandF(0.95f, 1.08f));
            SetAudioCueBanner(state, "[Wood rattling inside the CENTER CLOSET...]", Color{ 230, 175, 110, 255 });
            break;
        case 2:
            PlaySoundSafe(assets, assets->sfxFootsteps, 0.55f + 0.35f * intensity, pan, RandF(0.90f, 1.04f));
            SetAudioCueBanner(state, "[Footsteps echoing in the RIGHT CORRIDOR...]", Color{ 230, 175, 110, 255 });
            break;
        case 3:
            PlaySoundSafe(assets, assets->sfxBedRustle, 0.58f + 0.32f * intensity, pan, RandF(0.90f, 1.05f));
            SetAudioCueBanner(state, "[Something rustling on the BED BEHIND YOU...]", Color{ 230, 165, 115, 255 });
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

    // Prefer spawning somewhere the player is NOT currently staring (classic FNAF 4 dread!)
    int chosen = (offscreenCount > 0 && GetRandomValue(0, 100) < 85)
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
    state->flashGlareAlpha      = 0.34f;
    state->flashesFired        += 1;
    state->screenShakeTimer     = 0.12f;
    state->screenShakeIntensity = 5.0f;

    PlaySoundSafe(assets, assets->sfxFlashBurst, 0.85f, 0.50f, RandF(0.96f, 1.04f));

    // Check if the player is looking into a hallway / closet / bed that has a lurking guilt face!
    if (state->currentView != VIEW_BEDROOM) {
        int entryIdx = (int)state->currentView - 1; // VIEW_LEFT_HALL=1 -> 0, CLOSET=2 -> 1, RIGHT=3 -> 2, BED=4 -> 3
        if (entryIdx >= 0 && entryIdx < PENALTY_NUM_ENTRIES) {
            GuiltThreat& t = state->threats[entryIdx];
            if (t.active && t.status == THREAT_APPROACHING) {
                float progress = ClampF(t.timer / t.breakInDuration, 0.0f, 1.0f);
                float monsterSize = 200.0f;
                Vector2 monsterPos = GetMonsterScreenPos(state, entryIdx, progress, &monsterSize);

                float dx = state->beamPos.x - monsterPos.x;
                float dy = state->beamPos.y - monsterPos.y;
                float dist = sqrtf(dx * dx + dy * dy);
                float hitRadius = state->config.burstBeamRadius * 0.88f + monsterSize * 0.35f;

                if (dist <= hitRadius) {
                    t.status = THREAT_REPELLED;
                    t.timer  = 0.0f;
                    state->facesRepelled += 1;
                    state->screenShakeTimer     = 0.22f;
                    state->screenShakeIntensity = 9.0f;

                    SpawnParticles(state, monsterPos, 28, Color{ 255, 240, 200, 235 });
                    SpawnParticles(state, monsterPos, 14, Color{ 200, 42, 42, 220 });

                    PlaySoundSafe(assets, assets->sfxRepelShriek, 0.92f, 0.50f, RandF(0.94f, 1.08f));
                    SetAudioCueBanner(state, "[IT SHRIEKS AND RECOILS INTO THE DARK!]", Color{ 170, 240, 185, 255 }, 1.35f);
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
        if (state->phase == PENALTY_PHASE_ACTIVE && state->currentView != VIEW_BEDROOM) {
            SwitchView(state, assets, VIEW_BEDROOM);
        } else {
            return PENALTY_EXIT_TO_MENU;
        }
    }

    // First-person mouse look parallax & flashlight target
    Vector2 mouse = GetMousePosition();
    state->beamPos = mouse;

    float normX = ClampF((mouse.x / (float)state->screenWidth) * 2.0f - 1.0f, -1.0f, 1.0f);
    float normY = ClampF((mouse.y / (float)state->screenHeight) * 2.0f - 1.0f, -1.0f, 1.0f);
    float targetOffX = -normX * 18.0f;
    float targetOffY = -normY * 10.0f;
    state->lookOffset.x = LerpF(state->lookOffset.x, targetOffX, ClampF(dt * 8.0f, 0.0f, 1.0f));
    state->lookOffset.y = LerpF(state->lookOffset.y, targetOffY, ClampF(dt * 8.0f, 0.0f, 1.0f));

    // Flicker & transient timers
    state->ambientFlicker = 0.94f + 0.06f * sinf(state->totalElapsed * 21.0f) * cosf(state->totalElapsed * 6.7f);
    if (state->flashCooldownTimer > 0.0f) state->flashCooldownTimer = ClampF(state->flashCooldownTimer - dt, 0.0f, state->config.flashCooldown);
    if (state->flashVisualTimer > 0.0f)   state->flashVisualTimer   = ClampF(state->flashVisualTimer - dt, 0.0f, state->flashVisualMax);
    if (state->flashGlareAlpha > 0.0f)    state->flashGlareAlpha    = ClampF(state->flashGlareAlpha - dt * 1.5f, 0.0f, 1.0f);
    if (state->audioCueTimer > 0.0f)      state->audioCueTimer      = ClampF(state->audioCueTimer - dt, 0.0f, 5.0f);

    if (state->screenShakeTimer > 0.0f) {
        state->screenShakeTimer = ClampF(state->screenShakeTimer - dt, 0.0f, 2.0f);
        state->currentShakeOffset.x = RandF(-state->screenShakeIntensity, state->screenShakeIntensity);
        state->currentShakeOffset.y = RandF(-state->screenShakeIntensity, state->screenShakeIntensity);
    } else {
        state->currentShakeOffset = Vector2{ 0.0f, 0.0f };
    }

    // View dash transition (swap scene right at the black peak of the dash blink)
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
            if (state->phaseTimer >= 2.5f || (skip && state->phaseTimer >= 0.40f)) {
                state->phase = PENALTY_PHASE_ACTIVE;
                state->phaseTimer = 0.0f;
            }
            break;
        }

        case PENALTY_PHASE_ACTIVE: {
            // Subtle looping ambient room drone
            state->ambientLoopTimer -= dt;
            if (state->ambientLoopTimer <= 0.0f) {
                PlaySoundSafe(assets, assets->sfxAmbient, 0.30f, 0.50f);
                state->ambientLoopTimer = 5.8f;
            }

            // Survive countdown (12:00 AM -> 6:00 AM)
            state->shiftTimeRemaining -= dt;
            if (state->shiftTimeRemaining <= 0.0f) {
                state->shiftTimeRemaining = 0.0f;
                state->phase = PENALTY_PHASE_VICTORY;
                state->phaseTimer = 0.0f;
                state->currentView = VIEW_BEDROOM;
                state->pendingView = VIEW_BEDROOM;
                for (int i = 0; i < PENALTY_NUM_ENTRIES; ++i) {
                    state->threats[i].active = false;
                }
                PlaySoundSafe(assets, assets->sfxDawnChime, 0.90f, 0.50f);
                break;
            }

            // ----------------------------------------------------------------
            // FNAF 4 First-Person Navigation (Keyboard + Clickable Doors)
            // ----------------------------------------------------------------
            bool navHandledByClick = false;
            if (state->viewTransitionTimer <= 0.02f) {
                // Direct WASD / Arrow shortcuts to dash to any vantage point
                if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT)) {
                    SwitchView(state, assets, (state->currentView == VIEW_LEFT_HALL) ? VIEW_BEDROOM : VIEW_LEFT_HALL);
                } else if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) {
                    SwitchView(state, assets, (state->currentView == VIEW_CLOSET) ? VIEW_BEDROOM : VIEW_CLOSET);
                } else if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) {
                    SwitchView(state, assets, (state->currentView == VIEW_RIGHT_HALL) ? VIEW_BEDROOM : VIEW_RIGHT_HALL);
                } else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) {
                    if (state->currentView == VIEW_BEDROOM) {
                        SwitchView(state, assets, VIEW_BED);
                    } else {
                        SwitchView(state, assets, VIEW_BEDROOM);
                    }
                } else if (IsKeyPressed(KEY_Q) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                    if (state->currentView != VIEW_BEDROOM) {
                        SwitchView(state, assets, VIEW_BEDROOM);
                    }
                }

                // Mouse click on interactive bedroom doorways or bottom pull-back bar
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    if (state->currentView == VIEW_BEDROOM) {
                        for (int e = 0; e < PENALTY_NUM_ENTRIES; ++e) {
                            Rectangle zone = GetBedroomHotspot(e, state->screenWidth, state->screenHeight);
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
                            SwitchView(state, assets, VIEW_BEDROOM);
                            navHandledByClick = true;
                        }
                    }
                }
            }

            // Burst-Flash trigger: Spacebar always flashes; Left-Click flashes when not clicking a nav door
            if (IsKeyPressed(KEY_SPACE) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !navHandledByClick)) {
                TriggerBurstFlash(state, assets);
            }

            // ----------------------------------------------------------------
            // Spawn & Advance Guilt Manifestations
            // ----------------------------------------------------------------
            state->nextSpawnTimer -= dt;
            if (state->nextSpawnTimer <= 0.0f) {
                TrySpawnThreat(state, assets);
                float lateBoost = (state->shiftTimeRemaining < state->config.shiftDuration * 0.30f) ? 0.80f : 1.0f;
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

                    // Mid-way eerie audio cue (~46% progress)
                    if (!t.midCuePlayed && progress >= 0.46f) {
                        t.midCuePlayed = true;
                        PlayEntryApproachCue(state, assets, i, 0.65f);
                    }

                    // FNAF 4 close-range RASPY BREATHING right outside the doorway (~72% progress)
                    if (progress >= 0.72f) {
                        t.breathRepeatTimer -= dt;
                        if (!t.breathCuePlayed || t.breathRepeatTimer <= 0.0f) {
                            t.breathCuePlayed = true;
                            t.breathRepeatTimer = 1.65f;
                            float pan = GetEntryAudioPan(i, state->currentView);
                            bool lookingHere = (EntryToView(i) == state->currentView);
                            float vol = lookingHere ? 0.95f : 0.62f;
                            PlaySoundSafe(assets, assets->sfxBreathing, vol, pan, RandF(0.92f, 1.05f));

                            char msg[64];
                            std::snprintf(msg, sizeof(msg), "[HEAVY BREATHING AT %s — FLASH IT!]", GetEntryShortName(i));
                            SetAudioCueBanner(state, msg, Color{ 245, 75, 75, 255 }, 1.55f);
                        }
                    }

                    // Timer expired -> JUMPSCARE!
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

            // Rising heartbeat tension when any intruder passes 40%
            if (state->phase == PENALTY_PHASE_ACTIVE && maxDanger > 0.40f) {
                state->heartbeatTimer -= dt;
                if (state->heartbeatTimer <= 0.0f) {
                    float tNorm = ClampF((maxDanger - 0.40f) / 0.60f, 0.0f, 1.0f);
                    state->heartbeatTimer = LerpF(0.95f, 0.34f, tNorm);
                    PlaySoundSafe(assets, assets->sfxHeartbeat, 0.25f + 0.52f * tNorm, 0.50f);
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

    // Ambient room darkness (bedroom hub is slightly moonlit so doors are readable;
    // hallways/closet/bed are near pitch-black so your flashlight reveals the horror!)
    unsigned char ambR = (state->currentView == VIEW_BEDROOM) ? 38 : 14;
    unsigned char ambG = (state->currentView == VIEW_BEDROOM) ? 38 : 13;
    unsigned char ambB = (state->currentView == VIEW_BEDROOM) ? 48 : 20;

    if (state->phase == PENALTY_PHASE_VICTORY) {
        float dawn = ClampF(state->phaseTimer / 1.5f, 0.0f, 1.0f);
        ambR = (unsigned char)LerpF((float)ambR, 235.0f, dawn);
        ambG = (unsigned char)LerpF((float)ambG, 215.0f, dawn);
        ambB = (unsigned char)LerpF((float)ambB, 190.0f, dawn);
    } else if (flashCurve > 0.01f) {
        ambR = (unsigned char)ClampF((float)ambR + 62.0f * flashCurve, 0.0f, 255.0f);
        ambG = (unsigned char)ClampF((float)ambG + 58.0f * flashCurve, 0.0f, 255.0f);
        ambB = (unsigned char)ClampF((float)ambB + 54.0f * flashCurve, 0.0f, 255.0f);
    }

    BeginTextureMode(state->lightMask);
        ClearBackground(Color{ ambR, ambG, ambB, 255 });

        BeginBlendMode(BLEND_ADDITIVE);
            Vector2 aim = {
                state->beamPos.x + state->currentShakeOffset.x,
                state->beamPos.y + state->currentShakeOffset.y
            };

            // 1. Always-on dim flashlight spot following the mouse
            float dimScale = (state->flashCooldownTimer > 0.0f ? 0.60f : 0.85f) * state->ambientFlicker;
            DrawRadialGlow(aim, state->config.dimBeamRadius * 1.25f,
                           Color{ (unsigned char)(140 * dimScale), (unsigned char)(132 * dimScale), (unsigned char)(105 * dimScale), 255 },
                           Color{ 0, 0, 0, 0 });
            DrawRadialGlow(aim, state->config.dimBeamRadius * 0.58f,
                           Color{ (unsigned char)(115 * dimScale), (unsigned char)(110 * dimScale), (unsigned char)(90 * dimScale), 255 },
                           Color{ 0, 0, 0, 0 });

            // 2. High-intensity BURST-FLASH illumination bloom
            if (flashRatio > 0.005f) {
                float rOuter = state->config.burstBeamRadius * (0.90f + 0.25f * flashRatio);
                float rInner = rOuter * 0.55f;
                DrawRadialGlow(aim, rOuter,
                               Color{ (unsigned char)(245 * flashRatio), (unsigned char)(238 * flashRatio), (unsigned char)(215 * flashRatio), 255 },
                               Color{ 0, 0, 0, 0 });
                DrawRadialGlow(aim, rInner,
                               Color{ (unsigned char)(255 * flashCurve), (unsigned char)(252 * flashCurve), (unsigned char)(240 * flashCurve), 255 },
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

    // Slight overscan (48px) so first-person head parallax & shake never reveal black borders
    const float padX = 36.0f;
    const float padY = 24.0f;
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
        // Fallback geometric hallway if image missing
        ClearBackground(Color{ 24, 22, 26, 255 });
        DrawRectangleLinesEx(Rectangle{ sw * 0.25f, sh * 0.15f, sw * 0.50f, sh * 0.70f }, 4.0f, Color{ 70, 58, 52, 255 });
    }
}

static void DrawCurrentViewMonster(const PenaltyState* state, const PenaltyAssets* assets) {
    if (state->currentView == VIEW_BEDROOM) {
        // When standing in the center bedroom, draw subtle eerie peering eyes inside
        // any doorway/closet where a monster is already past 45% progress!
        for (int e = 0; e < 3; ++e) {
            const GuiltThreat& t = state->threats[e];
            if (!t.active || t.status != THREAT_APPROACHING) continue;
            float prog = ClampF(t.timer / t.breakInDuration, 0.0f, 1.0f);
            if (prog < 0.42f) continue;

            float vis = ClampF((prog - 0.42f) / 0.58f, 0.0f, 1.0f);
            Rectangle zone = GetBedroomHotspot(e, state->screenWidth, state->screenHeight);
            Vector2 eyeCenter = {
                zone.x + zone.width * (e == 0 ? 0.68f : (e == 2 ? 0.32f : 0.50f)) + state->lookOffset.x,
                zone.y + zone.height * 0.42f + state->lookOffset.y
            };
            if (assets != nullptr && assets->hasFaceTexture[t.variant]) {
                Texture2D tex = assets->faceTextures[t.variant];
                float sz = LerpF(72.0f, 128.0f, vis);
                Rectangle src = { 0, 0, (float)tex.width, (float)tex.height };
                Rectangle dst = { eyeCenter.x, eyeCenter.y, sz, sz };
                DrawTexturePro(tex, src, dst, Vector2{ sz * 0.5f, sz * 0.5f }, 0.0f,
                               ScaleAlpha(Color{ 140, 130, 130, 255 }, vis * 0.85f));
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
        // Subtle fade in from far shadow
        alpha = ClampF(0.30f + progress * 0.70f, 0.0f, 1.0f);
    } else {
        float rt = ClampF(t.timer / t.repelDuration, 0.0f, 1.0f);
        // Recoils rapidly back into the distance while burning away in white flash
        progress = ClampF(0.75f * (1.0f - rt), 0.0f, 1.0f);
        alpha = 1.0f - rt;
    }

    float size = 200.0f;
    Vector2 pos = GetMonsterScreenPos(state, entryIdx, progress, &size);

    // Uncanny horror twitch jitter
    float jitterMag = repelled ? 14.0f : (1.5f + progress * 4.5f);
    pos.x += sinf(state->totalElapsed * 38.0f + t.jitterSeed) * jitterMag;
    pos.y += cosf(state->totalElapsed * 47.0f + t.jitterSeed) * (jitterMag * 0.65f);

    if (assets != nullptr && assets->hasFaceTexture[t.variant]) {
        Texture2D tex = assets->faceTextures[t.variant];
        Rectangle src = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
        Rectangle dst = { pos.x, pos.y, size, size };
        Color tint = repelled
            ? ScaleAlpha(Color{ 255, 252, 230, 255 }, alpha)
            : ScaleAlpha(Color{ 235, 228, 228, 255 }, alpha);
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
        float pulseFreq = LerpF(4.0f, 15.0f, prog);
        float pulse = 0.40f + 0.60f * (0.5f + 0.5f * sinf(state->totalElapsed * pulseFreq + t.jitterSeed));

        // 1. Eerie glowing red pinprick eyes piercing the darkness when looking right at a close monster
        if (EntryToView(i) == state->currentView && prog > 0.35f) {
            float size = 200.0f;
            Vector2 pos = GetMonsterScreenPos(state, i, prog, &size);
            float eyeAlpha = ClampF((prog - 0.35f) / 0.45f, 0.0f, 1.0f) * 0.85f;
            Color glint = ScaleAlpha(Color{ 255, 45, 45, 255 }, eyeAlpha);
            DrawCircleV(Vector2{ pos.x - size * 0.11f, pos.y - size * 0.07f }, 3.0f + prog * 3.0f, glint);
            DrawCircleV(Vector2{ pos.x + size * 0.11f, pos.y - size * 0.07f }, 3.0f + prog * 3.0f, glint);
        }

        // 2. Subtle directional edge glow / indicator (intensifies from amber -> crimson as break-in nears)
        Color edgeCol = (prog < 0.60f)
            ? Color{ 210, 155, 85, (unsigned char)(115.0f * pulse * (0.4f + prog)) }
            : Color{ 235, 42, 42,  (unsigned char)(215.0f * pulse) };

        if (i == 0 && state->currentView != VIEW_LEFT_HALL) {
            DrawRectangleGradientH(0, 62, 54, sh - 120, edgeCol, Color{ 0, 0, 0, 0 });
            if (prog > 0.50f) DrawText("< [A]", 14, sh / 2 - 12, 20, edgeCol);
        } else if (i == 2 && state->currentView != VIEW_RIGHT_HALL) {
            DrawRectangleGradientH(sw - 54, 62, 54, sh - 120, Color{ 0, 0, 0, 0 }, edgeCol);
            if (prog > 0.50f) DrawText("[D] >", sw - 68, sh / 2 - 12, 20, edgeCol);
        } else if (i == 1 && state->currentView != VIEW_CLOSET) {
            DrawRectangleGradientV(sw / 3, 58, sw / 3, 42, edgeCol, Color{ 0, 0, 0, 0 });
            if (prog > 0.50f) {
                const char* wTxt = "^ [W] CLOSET ^";
                DrawText(wTxt, (sw - MeasureText(wTxt, 18)) / 2, 66, 18, edgeCol);
            }
        } else if (i == 3 && state->currentView != VIEW_BED) {
            DrawRectangleGradientV(sw / 4, sh - 72, sw / 2, 72, Color{ 0, 0, 0, 0 }, edgeCol);
            if (prog > 0.45f) {
                const char* bTxt = "v [S] CHECK BED BEHIND YOU v";
                DrawText(bTxt, (sw - MeasureText(bTxt, 18)) / 2, sh - 92, 18, edgeCol);
            }
        }
    }
}

static void DrawFirstPersonUI(const PenaltyState* state) {
    const int sw = state->screenWidth;
    const int sh = state->screenHeight;
    Vector2 mouse = GetMousePosition();

    // 1. Interactive Hover Prompts (so players can play with Mouse OR WASD effortlessly)
    if (state->phase == PENALTY_PHASE_ACTIVE && state->viewTransitionTimer <= 0.02f) {
        if (state->currentView == VIEW_BEDROOM) {
            const char* labels[4] = {
                "[A] CHECK LEFT HALL",
                "[W] CHECK CLOSET",
                "[D] CHECK RIGHT HALL",
                "[S] TURN AROUND TO BED"
            };
            for (int e = 0; e < PENALTY_NUM_ENTRIES; ++e) {
                Rectangle z = GetBedroomHotspot(e, sw, sh);
                bool hovered = CheckCollisionPointRec(mouse, z);
                Color border = hovered ? Color{ 255, 232, 170, 210 } : Color{ 165, 145, 130, 75 };
                if (e == 3) {
                    // Bottom FNAF-style translucent turn-around bar
                    DrawRectangleRec(z, hovered ? Color{ 45, 36, 38, 180 } : Color{ 18, 16, 22, 130 });
                    DrawRectangleLinesEx(z, 2.0f, border);
                    int tw = MeasureText(labels[e], 18);
                    DrawText(labels[e], (int)(z.x + (z.width - tw) * 0.5f), (int)(z.y + z.height * 0.34f), 18,
                             hovered ? Color{ 255, 240, 195, 255 } : Color{ 190, 180, 175, 200 });
                } else if (hovered) {
                    DrawRectangleLinesEx(z, 2.0f, border);
                    int tw = MeasureText(labels[e], 17);
                    DrawText(labels[e], (int)(z.x + (z.width - tw) * 0.5f), (int)(z.y + z.height - 32), 17, Color{ 255, 236, 180, 240 });
                }
            }
        } else {
            // Pull-back bar at bottom of screen (classic FNAF 4 style!)
            Rectangle backBar = { sw * 0.26f, sh * 0.87f, sw * 0.48f, sh * 0.10f };
            bool hovered = CheckCollisionPointRec(mouse, backBar);
            DrawRectangleRec(backBar, hovered ? Color{ 50, 38, 42, 195 } : Color{ 16, 14, 20, 140 });
            DrawRectangleLinesEx(backBar, 2.0f, hovered ? Color{ 255, 230, 170, 220 } : Color{ 140, 125, 120, 110 });
            const char* backTxt = "[S / RIGHT-CLICK]  STEP BACK TO BEDROOM";
            int tw = MeasureText(backTxt, 18);
            DrawText(backTxt, (int)(backBar.x + (backBar.width - tw) * 0.5f), (int)(backBar.y + backBar.height * 0.34f),
                     18, hovered ? Color{ 255, 242, 200, 255 } : Color{ 195, 185, 185, 210 });
        }

        // Diegetic Flashlight Charge Reticle at cursor
        float charge = (state->config.flashCooldown > 0.0f)
            ? (1.0f - state->flashCooldownTimer / state->config.flashCooldown)
            : 1.0f;
        bool ready = (state->flashCooldownTimer <= 0.001f);
        Color ringCol = ready ? Color{ 255, 242, 190, 225 } : Color{ 215, 105, 75, 210 };
        DrawCircleLines((int)mouse.x, (int)mouse.y, 15.0f, Color{ 85, 85, 95, 110 });
        DrawRing(mouse, 13.0f, 16.5f, -90.0f, -90.0f + 360.0f * charge, 24, ringCol);
        DrawCircleV(mouse, ready ? 2.5f : 1.5f, ringCol);
    }

    // 2. Top HUD Bar (FNAF 4 Night Clock + Location + Flashlight Status)
    DrawRectangle(0, 0, sw, 56, Color{ 7, 6, 11, 215 });
    DrawLine(0, 56, sw, 56, Color{ 78, 46, 50, 190 });

    // Left: Current View & Level
    const char* tierTag = (state->config.level <= 2) ? "EARLY"
                        : (state->config.level <= 4) ? "MID" : "LATE";
    DrawText(TextFormat("NIGHT %d (%s)  |  %s", state->config.level, tierTag, GetViewName(state->currentView)),
             18, 18, 19, Color{ 225, 212, 205, 255 });

    // Center: FNAF-style Hour Clock (12:00 AM -> 6:00 AM) + countdown bar
    float elapsedFrac = ClampF(1.0f - (state->shiftTimeRemaining / state->config.shiftDuration), 0.0f, 1.0f);
    int hour = (int)(elapsedFrac * 6.0f);
    int displayHour = (hour == 0) ? 12 : hour;
    const char* clockTxt = TextFormat("%d:00 AM   (%.1fs)", displayHour, state->shiftTimeRemaining);
    int cw = MeasureText(clockTxt, 23);
    DrawText(clockTxt, (sw - cw) / 2, 8, 23, Color{ 255, 232, 180, 255 });

    int barW = 220;
    int barX = (sw - barW) / 2;
    DrawRectangle(barX, 38, barW, 8, Color{ 34, 30, 38, 255 });
    DrawRectangle(barX, 38, (int)((float)barW * elapsedFrac), 8, Color{ 218, 168, 95, 255 });
    DrawRectangleLines(barX, 38, barW, 8, Color{ 110, 92, 82, 190 });

    // Right: Repelled count + Flash readiness
    const char* repTxt = TextFormat("REPELLED: %d", state->facesRepelled);
    DrawText(repTxt, sw - MeasureText(repTxt, 19) - 20, 8, 19, Color{ 215, 210, 210, 255 });

    bool flashReady = (state->flashCooldownTimer <= 0.001f);
    const char* flTxt = flashReady ? "FLASH READY [CLICK / SPACE]" : "RECHARGING FLASH...";
    Color flCol = flashReady ? Color{ 255, 236, 165, 255 } : Color{ 220, 110, 80, 255 };
    DrawText(flTxt, sw - MeasureText(flTxt, 14) - 20, 34, 14, flCol);

    // 3. Atmospheric Audio Cue Subtitle Banner (fade out smoothly)
    if (state->audioCueTimer > 0.01f && state->phase == PENALTY_PHASE_ACTIVE) {
        float a = ClampF(state->audioCueTimer / 0.45f, 0.0f, 1.0f);
        int tw = MeasureText(state->audioCueText, 18);
        int bx = (sw - tw) / 2 - 16;
        int by = 66;
        DrawRectangle(bx, by, tw + 32, 30, ScaleAlpha(Color{ 10, 8, 14, 195 }, a));
        DrawRectangleLines(bx, by, tw + 32, 30, ScaleAlpha(state->audioCueColor, a * 0.75f));
        DrawText(state->audioCueText, (sw - tw) / 2, by + 6, 18, ScaleAlpha(state->audioCueColor, a));
    }

    // 4. Compact Key Legend at very bottom
    const char* hint = "A: Left Hall  |  W: Closet  |  D: Right Hall  |  S: Bed / Back  |  CLICK / SPACE: Burst-Flash  |  F1: Debug";
    DrawText(hint, (sw - MeasureText(hint, 13)) / 2, sh - 18, 13, Color{ 140, 135, 145, 175 });
}

static void DrawDebugOverlay(const PenaltyState* state) {
    if (!state->showDebugOverlay) return;

    DrawRectangle(16, 102, 315, 175, Color{ 8, 12, 16, 215 });
    DrawRectangleLines(16, 102, 315, 175, Color{ 90, 255, 145, 190 });
    DrawText(TextFormat("DEBUG (F1) - Level %d | Max Threats: %d", state->config.level, state->config.maxConcurrentThreats),
             26, 110, 14, GREEN);

    for (int i = 0; i < PENALTY_NUM_ENTRIES; ++i) {
        const GuiltThreat& t = state->threats[i];
        int y = 136 + i * 24;
        if (!t.active) {
            DrawText(TextFormat("%-10s : clear", GetEntryShortName(i)), 26, y, 14, Color{ 140, 150, 155, 220 });
        } else if (t.status == THREAT_APPROACHING) {
            float rem = t.breakInDuration - t.timer;
            int pct = (int)(ClampF(t.timer / t.breakInDuration, 0.0f, 1.0f) * 100.0f);
            Color c = (pct >= 70) ? RED : YELLOW;
            DrawText(TextFormat("%-10s : %3d%% (%.1fs left)", GetEntryShortName(i), pct, rem), 26, y, 14, c);
        } else {
            DrawText(TextFormat("%-10s : REPELLED!", GetEntryShortName(i)), 26, y, 14, SKYBLUE);
        }
    }
    DrawText(TextFormat("Next spawn in: %.2fs", state->nextSpawnTimer), 26, 240, 13, RAYWHITE);
}

static void DrawPhaseOverlays(const PenaltyState* state, const PenaltyAssets* assets) {
    const int sw = state->screenWidth;
    const int sh = state->screenHeight;

    // Fast dark blink during first-person dash between room & doorways
    if (state->viewTransitionTimer > 0.001f && state->phase == PENALTY_PHASE_ACTIVE) {
        float half = state->viewTransitionMax * 0.5f;
        float distFromPeak = fabsf(state->viewTransitionTimer - half) / half;
        float blinkAlpha = ClampF(1.0f - distFromPeak, 0.0f, 1.0f) * 0.92f;
        DrawRectangle(0, 0, sw, sh, ScaleAlpha(BLACK, blinkAlpha));
    }

    if (state->phase == PENALTY_PHASE_INTRO) {
        float fade = (state->phaseTimer > 1.95f) ? ClampF(1.0f - (state->phaseTimer - 1.95f) / 0.55f, 0.0f, 1.0f) : 1.0f;
        DrawRectangle(0, 0, sw, sh, ScaleAlpha(Color{ 5, 4, 8, 232 }, fade));

        const char* title = "THE CONFESSOR FINDS YOU GUILTY";
        const char* sub1  = TextFormat("NIGHT WATCH PENALTY  -  LEVEL %d  (12:00 AM -> 6:00 AM)", state->config.level);
        const char* sub2  = "Listen for footsteps, rattles & breathing. Check [A] Left, [W] Closet, [D] Right, [S] Bed.";
        const char* sub3  = "Aim your flashlight and CLICK / SPACE to burst-flash them back into the dark!";

        DrawText(title, (sw - MeasureText(title, 36)) / 2, sh / 2 - 82, 36, ScaleAlpha(Color{ 230, 58, 58, 255 }, fade));
        DrawText(sub1,  (sw - MeasureText(sub1, 22)) / 2,  sh / 2 - 28, 22, ScaleAlpha(Color{ 245, 226, 185, 255 }, fade));
        DrawText(sub2,  (sw - MeasureText(sub2, 18)) / 2,  sh / 2 + 16, 18, ScaleAlpha(Color{ 205, 200, 198, 255 }, fade));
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

        // Violent scanline glitch bars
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
        const char* retry = "[R / CLICK / SPACE]  RETRY NIGHT WATCH";
        const char* esc   = "[ESC]  BACK TO MENU";

        DrawText(title, (sw - MeasureText(title, 46)) / 2, sh / 2 - 96, 46, Color{ 235, 52, 52, 255 });
        DrawText(cause, (sw - MeasureText(cause, 22)) / 2, sh / 2 - 36, 22, Color{ 235, 160, 140, 255 });
        DrawText(stats, (sw - MeasureText(stats, 19)) / 2, sh / 2 + 2,  19, Color{ 210, 198, 198, 255 });
        DrawText(retry, (sw - MeasureText(retry, 24)) / 2, sh / 2 + 54, 24, Color{ 255, 236, 182, 255 });
        DrawText(esc,   (sw - MeasureText(esc, 16)) / 2,   sh / 2 + 96, 16, Color{ 155, 145, 150, 220 });
    } else if (state->phase == PENALTY_PHASE_VICTORY) {
        float a = ClampF(state->phaseTimer / 0.80f, 0.0f, 1.0f);
        DrawRectangle(0, 0, sw, sh, ScaleAlpha(Color{ 18, 16, 20, 175 }, a));

        const char* clock = "6:00 AM";
        const char* title = "DAWN BREAKS - NIGHT WATCH SURVIVED";
        const char* stats = TextFormat("Level %d Cleared   |   Faces Repelled: %d   |   Flashes Used: %d",
                                       state->config.level, state->facesRepelled, state->flashesFired);
        const char* cont  = "[ENTER / CLICK / SPACE]  ADVANCE TO NEXT LEVEL";

        DrawText(clock, (sw - MeasureText(clock, 64)) / 2, sh / 2 - 118, 64, ScaleAlpha(Color{ 255, 236, 170, 255 }, a));
        DrawText(title, (sw - MeasureText(title, 30)) / 2, sh / 2 - 38,  30, ScaleAlpha(Color{ 235, 225, 215, 255 }, a));
        DrawText(stats, (sw - MeasureText(stats, 20)) / 2, sh / 2 + 12,  20, ScaleAlpha(Color{ 210, 208, 205, 255 }, a));
        DrawText(cont,  (sw - MeasureText(cont, 22)) / 2,  sh / 2 + 64,  22, ScaleAlpha(Color{ 180, 242, 195, 255 }, a));
    }
}

void DrawPenalty(const PenaltyState* state, const PenaltyAssets* assets) {
    if (state == nullptr) return;

    // 1. First-person pixel-art room/hallway/closet/bed scene + lurking horror monster
    DrawSceneBackground(state, assets);
    DrawCurrentViewMonster(state, assets);

    // Particles (flash ash & embers)
    for (int i = 0; i < PENALTY_MAX_PARTICLES; ++i) {
        const PenaltyParticle& p = state->particles[i];
        if (!p.active) continue;
        float a = ClampF(p.life / p.maxLife, 0.0f, 1.0f);
        DrawCircleV(p.pos, p.size * a, ScaleAlpha(p.color, a));
    }

    // 2. Apply offscreen darkness & volumetric first-person flashlight mask
    if (state->lightMaskLoaded) {
        BeginBlendMode(BLEND_MULTIPLIED);
            Rectangle src = { 0.0f, 0.0f, (float)state->lightMask.texture.width, -(float)state->lightMask.texture.height };
            DrawTextureRec(state->lightMask.texture, src, Vector2{ 0.0f, 0.0f }, WHITE);
        EndBlendMode();
    }

    // 3. Brief white-gold flash glare when firing the burst-flash
    if (state->flashGlareAlpha > 0.005f && state->phase == PENALTY_PHASE_ACTIVE) {
        DrawRectangle(0, 0, state->screenWidth, state->screenHeight,
                      ScaleAlpha(Color{ 255, 248, 225, 255 }, state->flashGlareAlpha));
    }

    // 4. Emissive red eyes, directional telegraphs, FNAF 4 UI, debug & phase overlays
    DrawEmissiveAndDirectionalCues(state);
    DrawFirstPersonUI(state);
    DrawDebugOverlay(state);
    DrawPhaseOverlays(state, assets);
}
