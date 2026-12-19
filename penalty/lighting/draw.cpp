#include "../internal.hpp"

using namespace penalty;

void DrawPenalty(const PenaltyState* state, const PenaltyAssets* assets) {
    if (state == nullptr) return;
    const PenaltyState& s = *state;

    drawScene(s, assets);

    // multiply the darkness texture over everything drawn so far.
    // the render texture is stored upside down, hence the negative height
    if (s.lightMaskLoaded) {
        BeginBlendMode(BLEND_MULTIPLIED);
            Rectangle src = { 0.0f, 0.0f, (float)s.lightMask.texture.width, -(float)s.lightMask.texture.height };
            DrawTextureRec(s.lightMask.texture, src, Vector2{ 0.0f, 0.0f }, WHITE);
        EndBlendMode();
    }

    if (s.flashGlareAlpha > 0.005f && s.phase == PENALTY_PHASE_ACTIVE) {
        DrawRectangle(0, 0, s.screenWidth, s.screenHeight,
                      withAlpha(Color{ 255, 248, 225, 255 }, s.flashGlareAlpha));
    }

    drawCues(s, assets);
    drawHud(s, assets);
    drawDebug(s, assets);
    drawOverlays(s, assets);
}
