#include "../internal.hpp"
#include "../../debug/penalty_debug.hpp"

namespace penalty {

// Unified Ctrl+D / F1 debug panel (lives in debug/penalty_debug.cpp)
void drawDebug(const PenaltyState& s, const PenaltyAssets* a) {
    if (!s.showDebugOverlay) return;

    PenaltyState& ms = const_cast<PenaltyState&>(s);
    Vector2 mouse = GetMousePosition();
    if (GetScreenWidth() > 0 && GetScreenHeight() > 0) {
        mouse.x *= (float)s.screenWidth / GetScreenWidth();
        mouse.y *= (float)s.screenHeight / GetScreenHeight();
    }

    PenaltyDebugActions act = DrawPenaltyDebugPanel(s, a, s.debugFreezeShift, mouse);
    if (act.instantSurvive) {
        ms.shiftTimeRemaining = 0.0f;
        ms.phase = PENALTY_PHASE_VICTORY;
        ms.phaseTimer = 0.0f;
        ms.currentView = VIEW_CELL;
        ms.pendingView = VIEW_CELL;
        for (int i = 0; i < PENALTY_NUM_ENTRIES; i++) ms.threats[i] = GuiltThreat{};
        playSfx(a, a->sfxDawnChime, VOL_DAWN_CHIME, PAN_CENTER);
    } else if (act.triggerJumpscare) {
        ms.phase = PENALTY_PHASE_JUMPSCARE;
        ms.phaseTimer = 0.0f;
        ms.jumpscareVariant = 0;
        ms.jumpscareEntry = 0;
        ms.screenShakeTimer = SHAKE_JUMPSCARE_SEC;
        ms.screenShakeIntensity = SHAKE_JUMPSCARE_POWER;
        playSfx(a, a->sfxJumpscare, VOL_JUMPSCARE, PAN_CENTER);
    } else if (act.forceSpawn) {
        trySpawnThreat(ms, a);
    } else if (act.toggleFreeze) {
        ms.debugFreezeShift = !ms.debugFreezeShift;
    }
}

}
