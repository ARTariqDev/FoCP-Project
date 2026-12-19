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

inline CleanFont LoadCleanSerifFont(int baseSize = 128) {
    const char* paths[] = {
        "/System/Library/Fonts/Supplemental/Georgia Bold.ttf",
        "/System/Library/Fonts/Supplemental/Times New Roman Bold.ttf",
        "C:/Windows/Fonts/georgiab.ttf",
        "C:/Windows/Fonts/timesbd.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSerif-Bold.ttf",
        "assets/rythm/horror_font.ttf",
        "../assets/rythm/horror_font.ttf"
    };
    int count = sizeof(paths) / sizeof(paths[0]);

    for (int i = 0; i < count; i++) {
        if (FileExists(paths[i])) {
            Font f = LoadFontEx(paths[i], baseSize, nullptr, 0);
            if (f.texture.id > 0) {
                SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
                return {f, true};
            }
        }
    }
    return {GetFontDefault(), false};
}

inline CleanFont LoadCleanSansFont(int baseSize = 48) {
    const char* paths[] = {
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/Supplemental/Georgia.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/System/Library/Fonts/Supplemental/Times New Roman.ttf",
        "assets/rythm/horror_font.ttf",
        "../assets/rythm/horror_font.ttf"
    };
    int count = sizeof(paths) / sizeof(paths[0]);

    for (int i = 0; i < count; i++) {
        if (FileExists(paths[i])) {
            Font f = LoadFontEx(paths[i], baseSize, nullptr, 0);
            if (f.texture.id > 0) {
                SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
                return {f, true};
            }
        }
    }
    return {GetFontDefault(), false};
}
