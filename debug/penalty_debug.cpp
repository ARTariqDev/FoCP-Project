#include "penalty_debug.hpp"
#include "debug_ui.hpp"
#include "../penalty/internal.hpp"

PenaltyDebugActions DrawPenaltyDebugPanel(const PenaltyState& s, const PenaltyAssets* a,
                                          bool freezeShift, Vector2 mouse) {
    PenaltyDebugActions actions{};
    if (!s.showDebugOverlay) return actions;

    Font font = (a != nullptr && a->hasTitleFont) ? a->titleFont : GetFontDefault();
    float scale = s.screenHeight / 760.0f;
    if (scale < 0.80f) scale = 0.80f;

    float w = 320.0f * scale;
    float h = 344.0f * scale;
    Rectangle panel = {16.0f * scale, 96.0f * scale, w, h};
    DrawDebugPanelBox(panel, "PENALTY DEBUG [Ctrl+Q/F1]", font, scale);

    float x = panel.x + 12.0f * scale;
    float y = panel.y + 38.0f * scale;
    float step = 20.0f * scale;
    float fs = 13.5f * scale;

    DrawTextEx(font, TextFormat("LVL %d | MAX %d | LEFT %.1fs%s",
               s.config.level, s.config.maxConcurrentThreats, s.shiftTimeRemaining,
               freezeShift ? " [FROZEN]" : ""),
               {x, y}, fs, 0.7f, RAYWHITE);
    y += step + 2.0f * scale;

    for (int i = 0; i < PENALTY_NUM_ENTRIES; i++) {
        const GuiltThreat& t = s.threats[i];
        if (!t.active) {
            DrawTextEx(font, TextFormat("%-13s : clear", penalty::entryName(i)),
                       {x, y}, fs, 0.7f, {145, 155, 158, 225});
        } else if (t.status == THREAT_APPROACHING) {
            int pct = (int)(penalty::clampf(t.timer / t.breakInDuration, 0.0f, 1.0f) * 100.0f);
            DrawTextEx(font, TextFormat("%-13s : %3d%% (%.1fs)", penalty::entryName(i), pct, t.breakInDuration - t.timer),
                       {x, y}, fs, 0.7f, pct >= 70 ? RED : YELLOW);
        } else {
            DrawTextEx(font, TextFormat("%-13s : repelled", penalty::entryName(i)),
                       {x, y}, fs, 0.7f, SKYBLUE);
        }
        y += step;
    }

    DrawTextEx(font, TextFormat("next %.2fs | beam %.0f/%.0f",
               s.nextSpawnTimer, s.config.dimBeamRadius, s.config.burstBeamRadius),
               {x, y}, 12.5f * scale, 0.6f, {195, 208, 210, 235});
    y += step + 8.0f * scale;

    float bw = w - 24.0f * scale;
    float bh = 30.0f * scale;
    float bgap = 6.0f * scale;

    if (DrawDebugActionBtn({x, y, bw, bh}, "Instant Survive (Skip)", font, scale, mouse, {110, 240, 175, 220})) {
        actions.instantSurvive = true;
    }
    y += bh + bgap;
    if (DrawDebugActionBtn({x, y, bw, bh}, "Trigger Jumpscare", font, scale, mouse, {235, 95, 95, 220})) {
        actions.triggerJumpscare = true;
    }
    y += bh + bgap;
    if (DrawDebugActionBtn({x, y, bw, bh}, "Force Spawn Threat", font, scale, mouse, {235, 195, 110, 220})) {
        actions.forceSpawn = true;
    }
    y += bh + bgap;
    if (DrawDebugActionBtn({x, y, bw, bh}, freezeShift ? "Freeze Shift: ON" : "Freeze Shift: OFF",
                           font, scale, mouse, freezeShift ? Color{140, 225, 250, 245} : Color{135, 145, 140, 190})) {
        actions.toggleFreeze = true;
    }

    return actions;
}
