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
    float ambR = inCell ? AMBIENT_CELL_R : AMBIENT_PASSAGE_R;
    float ambG = inCell ? AMBIENT_CELL_G : AMBIENT_PASSAGE_G;
    float ambB = inCell ? AMBIENT_CELL_B : AMBIENT_PASSAGE_B;

    if (s.phase == PENALTY_PHASE_VICTORY) {
        float dawn = clampf(s.phaseTimer / DAWN_FADE_SEC, 0.0f, 1.0f);
        ambR = lerpf(ambR, AMBIENT_DAWN_R, dawn);
        ambG = lerpf(ambG, AMBIENT_DAWN_G, dawn);
        ambB = lerpf(ambB, AMBIENT_DAWN_B, dawn);
    } else if (flashSq > 0.01f) {
        ambR += FLASH_BOUNCE_R * flashSq;
        ambG += FLASH_BOUNCE_G * flashSq;
        ambB += FLASH_BOUNCE_B * flashSq;
    }

    BeginTextureMode(s.lightMask);
        ClearBackground(Color{ (unsigned char)clampf(ambR, 0, 255),
                               (unsigned char)clampf(ambG, 0, 255),
                               (unsigned char)clampf(ambB, 0, 255), 255 });

        BeginBlendMode(BLEND_ADDITIVE);
            Vector2 aim = { s.beamPos.x + s.currentShakeOffset.x, s.beamPos.y + s.currentShakeOffset.y };

            // normal flashlight, dimmer while recharging
            float k = (s.flashCooldownTimer > 0.0f ? DIM_BEAM_RECHARGE_BRIGHT : DIM_BEAM_READY_BRIGHT) * s.ambientFlicker;
            drawGlow(aim, s.config.dimBeamRadius * DIM_OUTER_SCALE,
                     Color{ (unsigned char)(165 * k), (unsigned char)(155 * k), (unsigned char)(126 * k), 255 },
                     Color{ 0, 0, 0, 0 });
            drawGlow(aim, s.config.dimBeamRadius * DIM_INNER_SCALE,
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
