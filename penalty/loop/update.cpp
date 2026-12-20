#include "../internal.hpp"
#include "../../debug/debug_ui.hpp"

#include <cmath>

using namespace penalty;

namespace {

// mouse parallax, flicker, shake, and the short black blink between views
void updateEffects(PenaltyState& s, float dt) {
    Vector2 mouse = GetMousePosition();
    s.beamPos = mouse;

    float nx = clampf(mouse.x / s.screenWidth  * 2.0f - 1.0f, -1.0f, 1.0f);
    float ny = clampf(mouse.y / s.screenHeight * 2.0f - 1.0f, -1.0f, 1.0f);
    float follow = clampf(dt * PARALLAX_FOLLOW_SPEED, 0.0f, 1.0f);
    s.lookOffset.x = lerpf(s.lookOffset.x, -nx * PARALLAX_MAX_X, follow);
    s.lookOffset.y = lerpf(s.lookOffset.y, -ny * PARALLAX_MAX_Y, follow);

    s.ambientFlicker = FLICKER_BASE + FLICKER_AMP * sinf(s.totalElapsed * FLICKER_FREQ_A) * cosf(s.totalElapsed * FLICKER_FREQ_B);

    if (s.flashCooldownTimer > 0.0f) s.flashCooldownTimer = clampf(s.flashCooldownTimer - dt, 0.0f, s.config.flashCooldown);
    if (s.flashVisualTimer > 0.0f)   s.flashVisualTimer   = clampf(s.flashVisualTimer - dt, 0.0f, s.flashVisualMax);
    if (s.flashGlareAlpha > 0.0f)    s.flashGlareAlpha    = clampf(s.flashGlareAlpha - dt * FLASH_GLARE_FADE_SPEED, 0.0f, 1.0f);
    if (s.audioCueTimer > 0.0f)      s.audioCueTimer      = clampf(s.audioCueTimer - dt, 0.0f, 5.0f);

    if (s.screenShakeTimer > 0.0f) {
        s.screenShakeTimer -= dt;
        s.currentShakeOffset.x = randf(-s.screenShakeIntensity, s.screenShakeIntensity);
        s.currentShakeOffset.y = randf(-s.screenShakeIntensity, s.screenShakeIntensity);
    } else {
        s.currentShakeOffset = Vector2{ 0.0f, 0.0f };
    }

    // swap the view once the screen is fully black
    if (s.viewTransitionTimer > 0.0f) {
        float before = s.viewTransitionTimer;
        s.viewTransitionTimer = clampf(before - dt, 0.0f, s.viewTransitionMax);
        float half = s.viewTransitionMax * 0.5f;
        if (before > half && s.viewTransitionTimer <= half) s.currentView = s.pendingView;
    }
}

void updateParticles(PenaltyState& s, float dt) {
    for (int i = 0; i < PENALTY_MAX_PARTICLES; i++) {
        PenaltyParticle& p = s.particles[i];
        if (!p.active) continue;

        p.life -= dt;
        if (p.life <= 0.0f) { p.active = false; continue; }

        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
        p.vel.x *= 1.0f - dt * PARTICLE_DRAG;
        p.vel.y *= 1.0f - dt * PARTICLE_DRAG;
    }
}

bool confirmPressed() {
    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

}

PenaltyOutcome UpdatePenalty(PenaltyState* state, const PenaltyAssets* assets, float dt) {
    if (state == nullptr) return PENALTY_RUNNING;
    PenaltyState& s = *state;
    if (dt > MAX_FRAME_DT) dt = MAX_FRAME_DT;   // don't let a lag spike skip through the whole game

    s.totalElapsed += dt;
    s.phaseTimer   += dt;

    if (IsDebugTogglePressed(true)) s.showDebugOverlay = !s.showDebugOverlay;
    if (IsKeyPressed(KEY_ESCAPE)) {
        // escape first backs out of a passage, then leaves
        if (s.phase == PENALTY_PHASE_ACTIVE && s.currentView != VIEW_CELL) switchView(s, assets, VIEW_CELL);
        else return PENALTY_EXIT_TO_MENU;
    }

    updateEffects(s, dt);
    updateParticles(s, dt);

    switch (s.phase) {
        case PENALTY_PHASE_INTRO:
            if (s.phaseTimer >= INTRO_DURATION || (confirmPressed() && s.phaseTimer >= INTRO_SKIP_DELAY)) {
                s.phase = PENALTY_PHASE_ACTIVE;
                s.phaseTimer = 0.0f;
            }
            break;

        case PENALTY_PHASE_ACTIVE:
            updateActive(s, assets, dt);
            break;

        case PENALTY_PHASE_JUMPSCARE:
            if (s.phaseTimer >= JUMPSCARE_DURATION) {
                s.phase = PENALTY_PHASE_RETRY;
                s.phaseTimer = 0.0f;
            }
            break;

        case PENALTY_PHASE_RETRY:
            if (s.phaseTimer >= RETRY_INPUT_DELAY && (confirmPressed() || IsKeyPressed(KEY_R))) {
                ResetPenalty(&s, s.config.level);
            }
            break;

        case PENALTY_PHASE_VICTORY:
            if (s.phaseTimer >= VICTORY_INPUT_DELAY && confirmPressed()) return PENALTY_SURVIVED;
            break;
    }

    return PENALTY_RUNNING;
}
