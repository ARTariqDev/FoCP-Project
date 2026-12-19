#include "../internal.hpp"

using namespace penalty;

// Darkness is drawn into an offscreen texture: dark ambient colour, then the
// flashlight glows added on top. DrawPenalty multiplies that over the scene.
// Has to run before BeginDrawing().
void RenderPenaltyLightMask(const PenaltyState* state) {
    if (state == nullptr || !state->lightMaskLoaded) return;
    const PenaltyState& s = *state;

    float flash = (s.flashVisualMax > 0.0f) ? s.flashVisualTimer / s.flashVisualMax : 0.0f;
    float flashSq = flash * flash;

    // a bit brighter in the cell than in the passages
    bool inCell = (s.currentView == VIEW_CELL);
    float ambR = inCell ? 68.0f : 40.0f;
    float ambG = inCell ? 65.0f : 38.0f;
    float ambB = inCell ? 78.0f : 50.0f;

    if (s.phase == PENALTY_PHASE_VICTORY) {
        float dawn = clampf(s.phaseTimer / 1.5f, 0.0f, 1.0f);
        ambR = lerpf(ambR, 238.0f, dawn);
        ambG = lerpf(ambG, 218.0f, dawn);
        ambB = lerpf(ambB, 192.0f, dawn);
    } else if (flashSq > 0.01f) {
        ambR += 70.0f * flashSq;
        ambG += 65.0f * flashSq;
        ambB += 58.0f * flashSq;
    }

    BeginTextureMode(s.lightMask);
        ClearBackground(Color{ (unsigned char)clampf(ambR, 0, 255),
                               (unsigned char)clampf(ambG, 0, 255),
                               (unsigned char)clampf(ambB, 0, 255), 255 });

        BeginBlendMode(BLEND_ADDITIVE);
            Vector2 aim = { s.beamPos.x + s.currentShakeOffset.x, s.beamPos.y + s.currentShakeOffset.y };

            // normal flashlight, dimmer while recharging
            float k = (s.flashCooldownTimer > 0.0f ? 0.72f : 0.94f) * s.ambientFlicker;
            drawGlow(aim, s.config.dimBeamRadius * 1.28f,
                     Color{ (unsigned char)(165 * k), (unsigned char)(155 * k), (unsigned char)(126 * k), 255 },
                     Color{ 0, 0, 0, 0 });
            drawGlow(aim, s.config.dimBeamRadius * 0.65f,
                     Color{ (unsigned char)(135 * k), (unsigned char)(128 * k), (unsigned char)(105 * k), 255 },
                     Color{ 0, 0, 0, 0 });

            // the flash itself
            if (flash > 0.005f) {
                float outer = s.config.burstBeamRadius * (0.92f + 0.24f * flash);
                drawGlow(aim, outer,
                         Color{ (unsigned char)(250 * flash), (unsigned char)(242 * flash), (unsigned char)(220 * flash), 255 },
                         Color{ 0, 0, 0, 0 });
                drawGlow(aim, outer * 0.60f,
                         Color{ (unsigned char)(255 * flashSq), (unsigned char)(252 * flashSq), (unsigned char)(242 * flashSq), 255 },
                         Color{ 0, 0, 0, 0 });
            }
        EndBlendMode();
    EndTextureMode();
}
