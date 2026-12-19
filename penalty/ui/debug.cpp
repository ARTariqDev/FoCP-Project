#include "../internal.hpp"

namespace penalty {

// F1 overlay, handy when tuning the difficulty
void drawDebug(const PenaltyState& s, const PenaltyAssets* a) {
    if (!s.showDebugOverlay) return;

    DrawRectangle(16, 102, 340, 178, Color{ 8, 12, 16, 215 });
    DrawRectangleLines(16, 102, 340, 178, Color{ 90, 255, 145, 190 });
    drawUiText(a, TextFormat("DEBUG - level %d, max threats %d", s.config.level, s.config.maxConcurrentThreats),
               26.0f, 110.0f, 16.0f, GREEN);

    for (int i = 0; i < PENALTY_NUM_ENTRIES; i++) {
        const GuiltThreat& t = s.threats[i];
        float y = 136.0f + i * 24.0f;

        if (!t.active) {
            drawUiText(a, TextFormat("%-14s : clear", entryName(i)), 26.0f, y, 16.0f, Color{ 140, 150, 155, 220 });
        } else if (t.status == THREAT_APPROACHING) {
            int pct = (int)(clampf(t.timer / t.breakInDuration, 0.0f, 1.0f) * 100.0f);
            drawUiText(a, TextFormat("%-14s : %3d%% (%.1fs left)", entryName(i), pct, t.breakInDuration - t.timer),
                       26.0f, y, 16.0f, pct >= 70 ? RED : YELLOW);
        } else {
            drawUiText(a, TextFormat("%-14s : repelled", entryName(i)), 26.0f, y, 16.0f, SKYBLUE);
        }
    }

    drawUiText(a, TextFormat("next spawn %.2fs | beam %.0f / %.0f", s.nextSpawnTimer,
                             s.config.dimBeamRadius, s.config.burstBeamRadius),
               26.0f, 242.0f, 15.0f, RAYWHITE);
}

}
