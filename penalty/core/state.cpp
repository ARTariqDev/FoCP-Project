#include "../internal.hpp"

#include <cstring>

void InitPenalty(PenaltyState* s, int level, int screenWidth, int screenHeight) {
    if (s == nullptr) return;
    std::memset(s, 0, sizeof(PenaltyState));

    s->screenWidth     = screenWidth;
    s->screenHeight    = screenHeight;
    s->lightMask       = LoadRenderTexture(screenWidth, screenHeight);
    s->lightMaskLoaded = (s->lightMask.id != 0);
    s->attemptCount    = 0;

    ResetPenalty(s, level);
}

// Starts a fresh attempt. The render texture is kept, only the gameplay state resets.
void ResetPenalty(PenaltyState* s, int level) {
    if (s == nullptr) return;

    s->config              = GetPenaltyConfigForLevel(level);
    s->phase               = PENALTY_PHASE_INTRO;
    s->currentView         = VIEW_CELL;
    s->pendingView         = VIEW_CELL;
    s->viewTransitionTimer = 0.0f;
    s->viewTransitionMax   = penalty::VIEW_SWITCH_SEC;

    s->phaseTimer          = 0.0f;
    s->shiftTimeRemaining  = s->config.shiftDuration;
    s->totalElapsed        = 0.0f;
    s->facesRepelled       = 0;
    s->flashesFired        = 0;
    s->attemptCount       += 1;

    s->lookOffset          = Vector2{ 0.0f, 0.0f };
    s->beamPos             = Vector2{ s->screenWidth * 0.5f, s->screenHeight * 0.5f };
    s->flashCooldownTimer  = 0.0f;
    s->flashVisualTimer    = 0.0f;
    s->flashVisualMax      = penalty::FLASH_VISUAL_SEC;
    s->flashGlareAlpha     = 0.0f;
    s->ambientFlicker      = 1.0f;

    s->screenShakeTimer     = 0.0f;
    s->screenShakeIntensity = 0.0f;
    s->currentShakeOffset   = Vector2{ 0.0f, 0.0f };
    s->heartbeatTimer       = 0.0f;
    s->ambientLoopTimer     = penalty::AMBIENT_FIRST_DELAY;
    s->jumpscareVariant     = 0;
    s->jumpscareEntry       = 0;

    s->audioCueText[0] = '\0';
    s->audioCueTimer   = 0.0f;
    s->audioCueColor   = Color{ 210, 185, 130, 255 };

    for (int i = 0; i < PENALTY_NUM_ENTRIES; i++)  s->threats[i]   = GuiltThreat{};
    for (int i = 0; i < PENALTY_MAX_PARTICLES; i++) s->particles[i] = PenaltyParticle{};

    s->nextSpawnTimer = penalty::FIRST_SPAWN_DELAY;
}

void CleanupPenalty(PenaltyState* s) {
    if (s == nullptr) return;
    if (s->lightMaskLoaded) {
        UnloadRenderTexture(s->lightMask);
        s->lightMaskLoaded = false;
    }
}
