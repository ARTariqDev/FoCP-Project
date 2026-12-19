#include "confessor_debug.hpp"
#include "debug_ui.hpp"

ConfessorDebugActions DrawConfessorDebugPanel(ConfessorDebugState& dbg, int level,
                                              const char* phaseName, int questionNum,
                                              int totalQuestions, bool isSinPrompt,
                                              int correctOptionIndex, Font font,
                                              int screenH, Vector2 mouse) {
    ConfessorDebugActions actions{};
    if (!dbg.enabled) return actions;

    float s = screenH / 760.0f;
    if (s < 0.80f) s = 0.80f;
    float w = 282.0f * s;
    float h = 296.0f * s;
    Rectangle panel = {14.0f * s, 58.0f * s, w, h};

    DrawDebugPanelBox(panel, "CONFESSOR DEBUG [Ctrl+Q/F1]", font, s);

    float x = panel.x + 12.0f * s;
    float y = panel.y + 38.0f * s;
    float step = 19.0f * s;
    float fs = 13.5f * s;

    DrawTextEx(font, TextFormat("LVL %d | %s", level, phaseName), {x, y}, fs, 0.7f, RAYWHITE);
    y += step;
    if (isSinPrompt) {
        DrawTextEx(font, TextFormat("SIN PROMPT | ANS: %c", 'A' + correctOptionIndex),
                   {x, y}, fs, 0.7f, {255, 195, 145, 255});
    } else {
        DrawTextEx(font, TextFormat("SEQ Q %d/%d | ANS: %c", questionNum, totalQuestions, 'A' + correctOptionIndex),
                   {x, y}, fs, 0.7f, {245, 225, 145, 255});
    }
    y += step + 10.0f * s;

    float bw = w - 24.0f * s;
    float bh = 30.0f * s;
    float bgap = 6.0f * s;

    if (DrawDebugActionBtn({x, y, bw, bh}, dbg.highlightCorrect ? "Highlight Ans: ON" : "Highlight Ans: OFF",
                           font, s, mouse, dbg.highlightCorrect ? Color{110, 245, 185, 245} : Color{135, 145, 140, 190})) {
        dbg.highlightCorrect = !dbg.highlightCorrect;
    }
    y += bh + bgap;
    if (DrawDebugActionBtn({x, y, bw, bh}, "Pick Correct Answer", font, s, mouse, {140, 225, 250, 230})) {
        actions.pickCorrect = true;
    }
    y += bh + bgap;
    if (DrawDebugActionBtn({x, y, bw, bh}, "Instant Pass (Skip)", font, s, mouse, {110, 240, 175, 220})) {
        actions.instantPass = true;
    }
    y += bh + bgap;
    if (DrawDebugActionBtn({x, y, bw, bh}, "Trigger Penalty", font, s, mouse, {235, 95, 95, 220})) {
        actions.triggerPenalty = true;
    }
    y += bh + bgap;
    if (DrawDebugActionBtn({x, y, bw, bh}, dbg.unlockAllNotes ? "All Notes: ON" : "All Notes: OFF",
                           font, s, mouse, dbg.unlockAllNotes ? Color{235, 195, 110, 245} : Color{135, 145, 140, 190})) {
        dbg.unlockAllNotes = !dbg.unlockAllNotes;
    }

    return actions;
}
