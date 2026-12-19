#pragma once

#include "raylib.h"

// Shared helpers for all section debug panels (Ctrl+Q or F1 everywhere).
// NOTE: We intentionally do NOT bind Cmd+Q so macOS never intercepts it as Quit.
inline bool IsDebugTogglePressed(bool allowF1Alias = true) {
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    if (ctrl && IsKeyPressed(KEY_Q)) return true;
    if (allowF1Alias && IsKeyPressed(KEY_F1)) return true;
    return false;
}

inline void DrawDebugPanelBox(Rectangle rec, const char* title, Font font, float scale) {
    DrawRectangleRec(rec, {8, 12, 14, 228});
    DrawRectangleLinesEx(rec, 2.0f, {96, 240, 145, 220});
    DrawTextEx(font, title, {rec.x + 12.0f * scale, rec.y + 8.0f * scale},
               15.0f * scale, 1.0f, {115, 255, 165, 255});
    DrawLineEx({rec.x + 8.0f * scale, rec.y + 29.0f * scale},
               {rec.x + rec.width - 8.0f * scale, rec.y + 29.0f * scale},
               1.0f, {75, 150, 100, 190});
}

inline bool DrawDebugActionBtn(Rectangle rec, const char* label, Font font,
                               float scale, Vector2 mouse, Color borderCol) {
    bool hover = CheckCollisionPointRec(mouse, rec);
    Color bg = hover ? Color{34, 52, 42, 245} : Color{18, 24, 24, 232};
    DrawRectangleRec(rec, bg);
    DrawRectangleLinesEx(rec, 1.5f, hover ? WHITE : borderCol);

    float fontSize = 13.5f * scale;
    Vector2 sz = MeasureTextEx(font, label, fontSize, 0.8f);
    DrawTextEx(font, label,
               {rec.x + (rec.width - sz.x) * 0.5f, rec.y + (rec.height - sz.y) * 0.5f},
               fontSize, 0.8f, hover ? WHITE : Color{226, 236, 228, 255});

    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
