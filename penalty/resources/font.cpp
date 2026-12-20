#include "../internal.hpp"
#include "helpers.hpp"
#include "ui_fonts.hpp"

namespace penalty {

void loadFonts(PenaltyAssets& a) {
    CleanFont shared = LoadCleanSerifFont(FONT_BASE_SIZE);
    a.titleFont = shared.font;
    a.hasTitleFont = shared.custom;
    // uiFont reuses the same pixel texture cleanly (only titleFont is unloaded)
    a.uiFont = shared.font;
    a.hasUiFont = false;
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
    return MeasureTextEx(pickFont(a, title), text, size, title ? FONT_TITLE_SPACING : FONT_UI_SPACING).x;
}

void drawUiText(const PenaltyAssets* a, const char* text, float x, float y, float size, Color col, bool title) {
    DrawTextEx(pickFont(a, title), text, Vector2{ x, y }, size, title ? FONT_TITLE_SPACING : FONT_UI_SPACING, col);
}

void drawCenteredText(const PenaltyAssets* a, const char* text, float y, float size, Color col, bool title) {
    DrawCenteredTextEx(pickFont(a, title), text, GetScreenWidth() * 0.5f, y, size, col, title ? FONT_TITLE_SPACING : FONT_UI_SPACING);
}

}
