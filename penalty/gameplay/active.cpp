#include "../internal.hpp"

#include <cstdio>

namespace penalty {

// threats that crept past BREATH_START_PROGRESS breathe at the player, repeating until dealt with
static void breatheIfClose(PenaltyState& s, const PenaltyAssets* a, GuiltThreat& t, float progress, float dt) {
    if (progress < BREATH_START_PROGRESS) return;

    t.breathRepeatTimer -= dt;
    if (t.breathCuePlayed && t.breathRepeatTimer > 0.0f) return;

    t.breathCuePlayed   = true;
    t.breathRepeatTimer = BREATH_REPEAT_SEC;
    bool lookingAtIt = (entryToView(t.entryIndex) == s.currentView);
    playSfx(a, a->sfxBreathing, lookingAtIt ? VOL_BREATH_NEAR : VOL_BREATH_FAR,
            entryPan(t.entryIndex, s.currentView), randf(0.92f, 1.05f));

    char msg[64];
    std::snprintf(msg, sizeof(msg), "[HEAVY BREATHING AT %s - FLASH IT!]", entryName(t.entryIndex));
    setCue(s, msg, Color{ 245, 78, 78, 255 }, CUE_BREATH_SEC);
}

static void startJumpscare(PenaltyState& s, const PenaltyAssets* a, const GuiltThreat& t) {
    s.phase                = PENALTY_PHASE_JUMPSCARE;
    s.phaseTimer           = 0.0f;
    s.jumpscareVariant     = t.variant;
    s.jumpscareEntry       = t.entryIndex;
    s.screenShakeTimer     = SHAKE_JUMPSCARE_SEC;
    s.screenShakeIntensity = SHAKE_JUMPSCARE_POWER;
    playSfx(a, a->sfxJumpscare, VOL_JUMPSCARE, PAN_CENTER);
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

        if (!t.midCuePlayed && progress >= MID_CUE_PROGRESS) {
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
    if (danger <= HEARTBEAT_START) return;

    s.heartbeatTimer -= dt;
    if (s.heartbeatTimer > 0.0f) return;

    float t = clampf((danger - HEARTBEAT_START) / (1.0f - HEARTBEAT_START), 0.0f, 1.0f);
    s.heartbeatTimer = lerpf(HEARTBEAT_SLOW_SEC, HEARTBEAT_FAST_SEC, t);
    playSfx(a, a->sfxHeartbeat, VOL_HEARTBEAT_MIN + VOL_HEARTBEAT_SCALE * t, PAN_CENTER);
}

// One frame of the actual night shift: clock, movement, flashing, spawning.
void updateActive(PenaltyState& s, const PenaltyAssets* a, float dt) {
    s.ambientLoopTimer -= dt;
    if (s.ambientLoopTimer <= 0.0f) {
        playSfx(a, a->sfxAmbient, VOL_AMBIENT, PAN_CENTER);
        s.ambientLoopTimer = AMBIENT_LOOP_SEC;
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
        playSfx(a, a->sfxDawnChime, VOL_DAWN_CHIME, PAN_CENTER);
        return;
    }

    bool clickUsedToMove = updateNavigation(s, a);
    if (IsKeyPressed(KEY_SPACE) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !clickUsedToMove)) {
        triggerFlash(s, a);
    }

    s.nextSpawnTimer -= dt;
    if (s.nextSpawnTimer <= 0.0f) {
        trySpawnThreat(s, a);
        bool lateShift = s.shiftTimeRemaining < s.config.shiftDuration * LATE_SHIFT_FRACTION;
        s.nextSpawnTimer = randf(s.config.spawnCooldownMin, s.config.spawnCooldownMax) * (lateShift ? LATE_SHIFT_SPAWN_MULT : 1.0f);
    }

    float danger = updateThreats(s, a, dt);
    if (s.phase == PENALTY_PHASE_ACTIVE) updateHeartbeat(s, a, danger, dt);
}

}
