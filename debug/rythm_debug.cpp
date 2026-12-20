#include "rythm_debug.hpp"
#include "debug_ui.hpp"

void DrawRhythmDebugRadii(float boardX, float boardW, float hitY, Font font,
                          const RhythmDebugStats& stats) {
    auto drawBand = [&](float radiusPx, Color col, const char* label) {
        if (radiusPx <= 0.5f) return;
        DrawLineEx({boardX, hitY - radiusPx}, {boardX + boardW, hitY - radiusPx}, 1.5f, col);
        DrawLineEx({boardX, hitY + radiusPx}, {boardX + boardW, hitY + radiusPx}, 1.5f, col);
        DrawTextEx(font, label, {boardX + 6.0f, hitY - radiusPx + 2.0f}, 11.0f, 1.0f, col);
    };

    drawBand(stats.hitRadiusPx,     {235, 95, 95, 195},   "HIT");
    drawBand(stats.twoPtRadiusPx,   {245, 200, 95, 195},  "2PT");
    drawBand(stats.perfectRadiusPx, {120, 245, 185, 210}, "PERF");
    drawBand(stats.amazingRadiusPx, {160, 235, 255, 225}, "AMZ");
}

RhythmDebugActions DrawRhythmDebugPanel(RhythmDebugState& dbg, const RhythmDebugStats& stats,
                                        Font font, int /*screenW*/, int screenH, Vector2 mouse,
                                        bool allowLevelSelect) {
    RhythmDebugActions actions{};
    if (!dbg.enabled) return actions;

    float s = screenH / 760.0f;
    if (s < 0.80f) s = 0.80f;
    float w = 278.0f * s;
    float h = (allowLevelSelect ? 388.0f : 332.0f) * s;
    Rectangle panel = {14.0f * s, 14.0f * s, w, h};

    DrawDebugPanelBox(panel, "RHYTHM DEBUG [Ctrl+Q/F1]", font, s);

    float x = panel.x + 12.0f * s;
    float y = panel.y + 38.0f * s;
    float step = 19.0f * s;
    float fs = 13.5f * s;

    DrawTextEx(font, TextFormat("LVL %d  D%d/4  %.0f/%.0fs", stats.level,
                   stats.difficultyLevel, stats.timeElapsed, stats.duration),
               {x, y}, fs, 0.7f, RAYWHITE);
    y += step;
    DrawTextEx(font, TextFormat("HITS %d/%d (need %d)", stats.hits, stats.totalNotes, stats.requiredHits),
               {x, y}, fs, 0.7f, {245, 220, 145, 255});
    y += step;
    DrawTextEx(font, TextFormat("MISS %d | COMBO %d | STEP %d", stats.misses, stats.combo, stats.monsterSteps),
               {x, y}, fs, 0.7f, {235, 165, 160, 255});
    y += step;
    DrawTextEx(font, TextFormat("RADII %.0f / %.0f / %.0f px", stats.hitRadiusPx, stats.perfectRadiusPx, stats.amazingRadiusPx),
               {x, y}, 12.0f * s, 0.6f, {150, 220, 240, 235});
    y += step + 10.0f * s;

    float bw = w - 24.0f * s;
    float bh = 30.0f * s;
    float bgap = 6.0f * s;

    if (allowLevelSelect) {
        const char* levelLabels[] = {"L1 15s", "L2 30s", "L3 45s", "L4 60s"};
        const float levelGap = 4.0f * s;
        const float levelButtonWidth = (bw - levelGap * 3.0f) / 4.0f;
        for (int level = 1; level <= 4; ++level) {
            const Rectangle levelButton{
                x + (level - 1) * (levelButtonWidth + levelGap), y,
                levelButtonWidth, bh
            };
            const Color tint = stats.level == level
                ? Color{110, 240, 175, 235} : Color{135, 145, 140, 190};
            if (DrawDebugActionBtn(levelButton, levelLabels[level - 1], font, s, mouse, tint)) {
                actions.selectedLevel = level;
            }
        }
        y += bh + bgap;
    }

    if (DrawDebugActionBtn({x, y, bw, bh}, "Instant Win (Skip)", font, s, mouse, {110, 240, 175, 220})) {
        actions.instantWin = true;
    }
    y += bh + bgap;
    if (DrawDebugActionBtn({x, y, bw, bh}, "Instant Fail", font, s, mouse, {235, 95, 95, 220})) {
        actions.instantFail = true;
    }
    y += bh + bgap;
    if (DrawDebugActionBtn({x, y, bw, bh}, "Skip +10s", font, s, mouse, {235, 195, 110, 220})) {
        actions.skipTenSec = true;
    }
    y += bh + bgap;
    if (DrawDebugActionBtn({x, y, bw, bh}, dbg.autoHit ? "Auto-Hit: ON" : "Auto-Hit: OFF",
                           font, s, mouse, dbg.autoHit ? Color{110, 245, 185, 245} : Color{135, 145, 140, 190})) {
        dbg.autoHit = !dbg.autoHit;
    }
    y += bh + bgap;
    if (DrawDebugActionBtn({x, y, bw, bh}, dbg.showRadii ? "Hit Radii: ON" : "Hit Radii: OFF",
                           font, s, mouse, dbg.showRadii ? Color{140, 225, 250, 245} : Color{135, 145, 140, 190})) {
        dbg.showRadii = !dbg.showRadii;
    }

    return actions;
}
