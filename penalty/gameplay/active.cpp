#include "../internal.hpp"

#include <cstdio>

namespace penalty {

// threats that crept past 72% breathe at the player, repeating until dealt with
static void breatheIfClose(PenaltyState& s, const PenaltyAssets* a, GuiltThreat& t, float progress, float dt) {
    if (progress < 0.72f) return;

    t.breathRepeatTimer -= dt;
    if (t.breathCuePlayed && t.breathRepeatTimer > 0.0f) return;

    t.breathCuePlayed   = true;
    t.breathRepeatTimer = 1.75f;
    bool lookingAtIt = (entryToView(t.entryIndex) == s.currentView);
    playSfx(a, a->sfxBreathing, lookingAtIt ? 0.95f : 0.65f,
            entryPan(t.entryIndex, s.currentView), randf(0.92f, 1.05f));

    char msg[64];
    std::snprintf(msg, sizeof(msg), "[HEAVY BREATHING AT %s - FLASH IT!]", entryName(t.entryIndex));
    setCue(s, msg, Color{ 245, 78, 78, 255 }, 1.65f);
}

static void startJumpscare(PenaltyState& s, const PenaltyAssets* a, const GuiltThreat& t) {
    s.phase                = PENALTY_PHASE_JUMPSCARE;
    s.phaseTimer           = 0.0f;
    s.jumpscareVariant     = t.variant;
    s.jumpscareEntry       = t.entryIndex;
    s.screenShakeTimer     = 1.45f;
    s.screenShakeIntensity = 28.0f;
    playSfx(a, a->sfxJumpscare, 0.98f, 0.5f);
}

// Advances every threat. Returns how close the nearest one is (0..1), used for the heartbeat.
static float updateThreats(PenaltyState& s, const PenaltyAssets* a, float dt) {
    float danger = 0.0f;

    for (int i = 0; i < PENALTY_NUM_ENTRIES; i++) {
        GuiltThreat& t = s.threats[i];
        if (!t.active) continue;
        t.timer += dt;

        if (t.status == THREAT_REPELLED) {
            if (t.timer >= t.repelDuration) t = GuiltThreat{};
            continue;
        }

        float progress = clampf(t.timer / t.breakInDuration, 0.0f, 1.0f);
        if (progress > danger) danger = progress;

        if (!t.midCuePlayed && progress >= 0.45f) {
            t.midCuePlayed = true;
            playApproachCue(s, a, i, 0.65f);
        }
        breatheIfClose(s, a, t, progress, dt);

        if (progress >= 1.0f) {
            startJumpscare(s, a, t);
            break;
        }
    }
    return danger;
}

static void updateHeartbeat(PenaltyState& s, const PenaltyAssets* a, float danger, float dt) {
    if (danger <= 0.45f) return;

    s.heartbeatTimer -= dt;
    if (s.heartbeatTimer > 0.0f) return;

    float t = clampf((danger - 0.45f) / 0.55f, 0.0f, 1.0f);
    s.heartbeatTimer = lerpf(0.98f, 0.36f, t);
    playSfx(a, a->sfxHeartbeat, 0.25f + 0.48f * t, 0.5f);
}

// One frame of the actual night shift: clock, movement, flashing, spawning.
void updateActive(PenaltyState& s, const PenaltyAssets* a, float dt) {
    s.ambientLoopTimer -= dt;
    if (s.ambientLoopTimer <= 0.0f) {
        playSfx(a, a->sfxAmbient, 0.28f, 0.5f);
        s.ambientLoopTimer = 5.8f;
    }

    if (!s.debugFreezeShift) {
        s.shiftTimeRemaining -= dt;
    }
    if (s.shiftTimeRemaining <= 0.0f) {
        s.shiftTimeRemaining = 0.0f;
        s.phase       = PENALTY_PHASE_VICTORY;
        s.phaseTimer  = 0.0f;
        s.currentView = VIEW_CELL;
        s.pendingView = VIEW_CELL;
        for (int i = 0; i < PENALTY_NUM_ENTRIES; i++) s.threats[i] = GuiltThreat{};
        playSfx(a, a->sfxDawnChime, 0.9f, 0.5f);
        return;
    }

    bool clickUsedToMove = updateNavigation(s, a);
    if (IsKeyPressed(KEY_SPACE) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !clickUsedToMove)) {
        triggerFlash(s, a);
    }

    s.nextSpawnTimer -= dt;
    if (s.nextSpawnTimer <= 0.0f) {
        trySpawnThreat(s, a);
        bool lateShift = s.shiftTimeRemaining < s.config.shiftDuration * 0.28f;
        s.nextSpawnTimer = randf(s.config.spawnCooldownMin, s.config.spawnCooldownMax) * (lateShift ? 0.88f : 1.0f);
    }

    float danger = updateThreats(s, a, dt);
    if (s.phase == PENALTY_PHASE_ACTIVE) updateHeartbeat(s, a, danger, dt);
}

}
