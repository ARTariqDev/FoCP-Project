#include "../internal.hpp"

#include <cmath>

namespace penalty {

// Hints drawn on top of the darkness: glowing eyes in the passage you're
// looking at, and a pulsing edge glow telling you where something is coming from.
void drawCues(const PenaltyState& s, const PenaltyAssets* a) {
    if (s.phase != PENALTY_PHASE_ACTIVE) return;
    const int sw = s.screenWidth;
    const int sh = s.screenHeight;

    for (int i = 0; i < PENALTY_NUM_ENTRIES; i++) {
        const GuiltThreat& t = s.threats[i];
        if (!t.active || t.status != THREAT_APPROACHING) continue;

        float progress = clampf(t.timer / t.breakInDuration, 0.0f, 1.0f);
        float pulseSpeed = lerpf(EDGE_PULSE_SLOW, EDGE_PULSE_FAST, progress);
        float pulse = 0.45f + 0.55f * (0.5f + 0.5f * sinf(s.totalElapsed * pulseSpeed + t.jitterSeed));

        if (entryToView(i) == s.currentView && progress > EYE_GLINT_PROGRESS) {
            float size = 200.0f;
            Vector2 pos = monsterPos(s, i, progress, &size);
            Color eye = withAlpha(Color{ 255, 48, 48, 255 }, clampf((progress - EYE_GLINT_PROGRESS) / 0.45f, 0.0f, 1.0f) * 0.88f);
            float r = 3.2f + progress * 3.0f;
            DrawCircleV(Vector2{ pos.x - size * 0.11f, pos.y - size * 0.07f }, r, eye);
            DrawCircleV(Vector2{ pos.x + size * 0.11f, pos.y - size * 0.07f }, r, eye);
        }

        if (entryToView(i) == s.currentView) continue;

        // amber at first, red once it's close
        Color edge = (progress < EDGE_DANGER_PROGRESS)
            ? Color{ 225, 175, 95, (unsigned char)(140.0f * pulse * (0.45f + progress * 0.55f)) }
            : Color{ 238, 48, 48, (unsigned char)(225.0f * pulse) };
        bool showKey = progress > EDGE_KEY_PROGRESS;

        switch (i) {
            case 0:
                DrawRectangleGradientH(0, 62, 58, sh - 120, edge, Color{ 0, 0, 0, 0 });
                if (showKey) drawUiText(a, "< [A]", 14.0f, sh * 0.5f - 12.0f, 22.0f, edge);
                break;
            case 1:
                DrawRectangleGradientV(sw / 3, 58, sw / 3, 44, edge, Color{ 0, 0, 0, 0 });
                if (showKey) drawCenteredText(a, "^ [W] IRON GRATE ^", 66.0f, 20.0f, edge);
                break;
            case 2:
                DrawRectangleGradientH(sw - 58, 62, 58, sh - 120, Color{ 0, 0, 0, 0 }, edge);
                if (showKey) drawUiText(a, "[D] >", sw - 74.0f, sh * 0.5f - 12.0f, 22.0f, edge);
                break;
            default:
                DrawRectangleGradientV(sw / 4, sh - 74, sw / 2, 74, Color{ 0, 0, 0, 0 }, edge);
                if (showKey) drawCenteredText(a, "v [S] CHECK REAR ALCOVE v", sh - 92.0f, 20.0f, edge);
                break;
        }
    }
}

}
