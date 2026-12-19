#include "../internal.hpp"

namespace penalty {

static Font tryLoadFont(const char* const* paths, int count, int baseSize, bool* ok) {
    *ok = false;
    for (int i = 0; i < count; i++) {
        if (!FileExists(paths[i])) continue;
        Font f = LoadFontEx(paths[i], baseSize, nullptr, 0);
        if (f.texture.id > 0) {
            SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
            *ok = true;
            return f;
        }
    }
    return GetFontDefault();
}

void loadFonts(PenaltyAssets& a) {
    // horror display font from the shared repo assets, falling back to serif
    const char* titlePaths[] = {
        "assets/rythm/horror_font.ttf",
        "../assets/rythm/horror_font.ttf",
        "C:/Windows/Fonts/georgiab.ttf",
        "/System/Library/Fonts/Supplemental/Georgia Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf"
    };
    // readable serif for HUD labels and cues
    const char* uiPaths[] = {
        "C:/Windows/Fonts/georgiab.ttf",
        "C:/Windows/Fonts/georgia.ttf",
        "/System/Library/Fonts/Supplemental/Georgia Bold.ttf",
        "/System/Library/Fonts/Supplemental/Georgia.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSerif-Bold.ttf",
        "assets/rythm/horror_font.ttf",
        "../assets/rythm/horror_font.ttf"
    };

    a.titleFont = tryLoadFont(titlePaths, 5, 72, &a.hasTitleFont);
    a.uiFont    = tryLoadFont(uiPaths,    8, 48, &a.hasUiFont);
}

void unloadFonts(PenaltyAssets& a) {
    if (a.hasTitleFont && a.titleFont.texture.id > 0) UnloadFont(a.titleFont);
    if (a.hasUiFont    && a.uiFont.texture.id > 0)    UnloadFont(a.uiFont);
    a.hasTitleFont = false;
    a.hasUiFont    = false;
    a.titleFont    = Font{};
    a.uiFont       = Font{};
}

static Font pickFont(const PenaltyAssets* a, bool title) {
    if (a == nullptr) return GetFontDefault();
    if (title && a->hasTitleFont) return a->titleFont;
    if (a->hasUiFont) return a->uiFont;
    if (a->hasTitleFont) return a->titleFont;
    return GetFontDefault();
}

float measureUiText(const PenaltyAssets* a, const char* text, float size, bool title) {
    Font f = pickFont(a, title);
    float spacing = title ? 1.8f : 1.0f;
    return MeasureTextEx(f, text, size, spacing).x;
}

void drawUiText(const PenaltyAssets* a, const char* text, float x, float y, float size, Color col, bool title) {
    Font f = pickFont(a, title);
    float spacing = title ? 1.8f : 1.0f;
    DrawTextEx(f, text, Vector2{ x, y }, size, spacing, col);
}

void drawCenteredText(const PenaltyAssets* a, const char* text, float y, float size, Color col, bool title) {
    float w = measureUiText(a, text, size, title);
    drawUiText(a, text, (GetScreenWidth() - w) * 0.5f, y, size, col, title);
}

}
