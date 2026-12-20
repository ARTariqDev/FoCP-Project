#pragma once

#include "raylib.h"
#include "raygui.h"

// Shared raygui theme & helpers for all section debug panels (Ctrl+Q or F1 everywhere).
// NOTE: We intentionally do NOT bind Cmd+Q so macOS never intercepts it as Quit.

inline bool IsDebugTogglePressed(bool allowF1Alias = true) {
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    if (ctrl && IsKeyPressed(KEY_Q)) return true;
    if (allowF1Alias && IsKeyPressed(KEY_F1)) return true;
    return false;
}

// Temporarily matches raygui mouse coordinates to render-buffer coordinates on HiDPI screens.
struct ScopedGuiScale {
    ScopedGuiScale(int renderW, int renderH) {
        if (GetScreenWidth() > 0 && GetScreenHeight() > 0) {
            SetMouseScale(static_cast<float>(renderW) / GetScreenWidth(),
                          static_cast<float>(renderH) / GetScreenHeight());
        }
    }
    ~ScopedGuiScale() { SetMouseScale(1.0f, 1.0f); }
};

inline void ApplyDarkDebugGuiStyle(Font font, float scale, Color accent = {96, 240, 145, 255}) {
    if (font.texture.id > 0) GuiSetFont(font);
    GuiSetStyle(DEFAULT, TEXT_SIZE, static_cast<int>(13.0f * scale));
    GuiSetStyle(DEFAULT, BACKGROUND_COLOR, ColorToInt({10, 12, 16, 232}));
    GuiSetStyle(DEFAULT, LINE_COLOR, ColorToInt({75, 130, 95, 210}));
    GuiSetStyle(DEFAULT, BORDER_WIDTH, 2);

    GuiSetStyle(DEFAULT, BASE_COLOR_NORMAL, ColorToInt({20, 26, 28, 238}));
    GuiSetStyle(DEFAULT, BORDER_COLOR_NORMAL, ColorToInt(accent));
    GuiSetStyle(DEFAULT, TEXT_COLOR_NORMAL, ColorToInt({228, 236, 230, 255}));

    GuiSetStyle(DEFAULT, BASE_COLOR_FOCUSED, ColorToInt({38, 56, 48, 245}));
    GuiSetStyle(DEFAULT, BORDER_COLOR_FOCUSED, ColorToInt(WHITE));
    GuiSetStyle(DEFAULT, TEXT_COLOR_FOCUSED, ColorToInt(WHITE));

    GuiSetStyle(DEFAULT, BASE_COLOR_PRESSED, ColorToInt({64, 96, 76, 255}));
    GuiSetStyle(DEFAULT, BORDER_COLOR_PRESSED, ColorToInt(accent));
    GuiSetStyle(DEFAULT, TEXT_COLOR_PRESSED, ColorToInt(WHITE));
}

inline void DrawDebugPanelBox(Rectangle rec, const char* title, Font font, float scale) {
    ApplyDarkDebugGuiStyle(font, scale);
    GuiPanel(rec, title);
}

inline bool DrawDebugActionBtn(Rectangle rec, const char* label, Font font,
                               float scale, Vector2 /*mouse*/, Color borderCol) {
    ApplyDarkDebugGuiStyle(font, scale, borderCol);
    return GuiButton(rec, label) != 0;
}

// Simple vertical button stack helper so debug panels don't repeat y += h + gap.
struct DebugBtnStack {
    float x, y, w, h, gap;
    Font font;
    float scale;

    bool button(const char* label, Color borderCol) {
        bool clicked = DrawDebugActionBtn({x, y, w, h}, label, font, scale, {}, borderCol);
        y += h + gap;
        return clicked;
    }
};
