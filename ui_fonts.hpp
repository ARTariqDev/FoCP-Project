#pragma once

#include "raylib.h"

struct CleanFont {
    Font font{};
    bool custom = false;

    void unload() {
        if (custom && font.texture.id > 0) {
            UnloadFont(font);
        }
        custom = false;
        font = Font{};
    }
};

// Loads our shared Undertale/Omori-style bitmap pixel font (assets/pixel_font.fnt)
// with crisp nearest-neighbor scaling so text stays sharp at any window size.
inline CleanFont LoadPixelBitmapFont() {
    const char* paths[] = {
        "assets/pixel_font.fnt",
        "../assets/pixel_font.fnt"
    };
    for (int i = 0; i < 2; i++) {
        if (FileExists(paths[i])) {
            Font f = LoadFont(paths[i]);
            if (f.texture.id > 0) {
                SetTextureFilter(f.texture, TEXTURE_FILTER_POINT);
                return {f, true};
            }
        }
    }
    Font fallback = GetFontDefault();
    SetTextureFilter(fallback.texture, TEXTURE_FILTER_POINT);
    return {fallback, false};
}

// Both font helpers now return the crisp retro pixel font so every screen shares one style.
inline CleanFont LoadCleanSerifFont(int /*baseSize*/ = 128) {
    return LoadPixelBitmapFont();
}

inline CleanFont LoadCleanSansFont(int /*baseSize*/ = 48) {
    return LoadPixelBitmapFont();
}

// Undertale/Omori-style sharp rectangular pixel box with a crisp double border.
inline void drawPixelBox(Rectangle rec, Color bg, Color border, float borderPx = 3.0f) {
    if (borderPx < 2.0f) borderPx = 2.0f;
    DrawRectangleRec(rec, bg);
    DrawRectangleLinesEx(rec, borderPx, border);

    // Subtle dark gap + inner hairline gives classic retro RPG box depth
    if (rec.width > borderPx * 6.0f && rec.height > borderPx * 6.0f) {
        Color inner = border;
        inner.a = (unsigned char)(border.a * 0.35f);
        float inset = borderPx + 2.0f;
        DrawRectangleLinesEx(
            {rec.x + inset, rec.y + inset, rec.width - inset * 2.0f, rec.height - inset * 2.0f},
            1.0f, inner
        );
    }
}

// Simple fullscreen black fade overlay (alpha: 0.0 = fully visible, 1.0 = fully black).
inline void drawFadeOverlay(int w, int h, float alpha) {
    if (alpha <= 0.001f) return;
    if (alpha > 1.0f) alpha = 1.0f;
    DrawRectangle(0, 0, w, h, {0, 0, 0, (unsigned char)(alpha * 255.0f)});
}
