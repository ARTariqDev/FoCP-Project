#pragma once

#include "raylib.h"

#include <filesystem>
#include <sstream>
#include <string>

// Shared file, asset, input, and text helpers used across all modules.
// Keeps every section from rewriting its own copy of the same utility code.

inline std::string FindGameFile(const char* path) {
    if (path == nullptr || path[0] == '\0') return "";
    if (FileExists(path)) return path;
    std::string parent = std::string("../") + path;
    if (FileExists(parent.c_str())) return parent;
    return "";
}

inline Texture2D LoadOptionalTexture(const char* path, int filter = TEXTURE_FILTER_POINT) {
    std::string full = FindGameFile(path);
    if (full.empty()) return Texture2D{};
    Texture2D tex = LoadTexture(full.c_str());
    if (tex.id > 0) SetTextureFilter(tex, filter);
    return tex;
}

inline Sound LoadOptionalSound(const char* path, float volume = 1.0f) {
    std::string full = FindGameFile(path);
    if (full.empty()) return Sound{};
    Sound sfx = LoadSound(full.c_str());
    SetSoundVolume(sfx, volume);
    return sfx;
}

inline Music LoadOptionalMusic(const char* path, float volume = 1.0f, bool looping = true) {
    std::string full = FindGameFile(path);
    if (full.empty()) return Music{};
    Music music = LoadMusicStream(full.c_str());
    music.looping = looping;
    SetMusicVolume(music, volume);
    return music;
}

inline void EnsureDataDir() {
    std::error_code ec;
    std::filesystem::create_directories("data", ec);
}

inline Vector2 GetMouseRenderPos(int renderW, int renderH) {
    Vector2 m = GetMousePosition();
    if (GetScreenWidth() > 0 && GetScreenHeight() > 0) {
        m.x *= static_cast<float>(renderW) / GetScreenWidth();
        m.y *= static_cast<float>(renderH) / GetScreenHeight();
    }
    return m;
}

inline void DrawCenteredTextEx(Font font, const char* text, float centerX, float y,
                               float size, Color color, float spacing = 1.0f) {
    Vector2 sz = MeasureTextEx(font, text, size, spacing);
    DrawTextEx(font, text, {centerX - sz.x * 0.5f, y}, size, spacing, color);
}

// Draws word-wrapped text inside a rectangle and returns the bottom Y reached.
inline float DrawWrappedTextEx(Font font, const std::string& text, Rectangle box,
                               float fontSize, float lineHeight, Color color, float spacing = 1.0f) {
    float y = box.y;
    std::istringstream paragraphs(text);
    std::string paragraph;

    while (std::getline(paragraphs, paragraph)) {
        std::istringstream words(paragraph);
        std::string word, line;
        while (words >> word) {
            std::string candidate = line.empty() ? word : (line + " " + word);
            if (!line.empty() && MeasureTextEx(font, candidate.c_str(), fontSize, spacing).x > box.width) {
                DrawTextEx(font, line.c_str(), {box.x, y}, fontSize, spacing, color);
                y += lineHeight;
                line = word;
            } else {
                line = candidate;
            }
        }
        if (!line.empty()) DrawTextEx(font, line.c_str(), {box.x, y}, fontSize, spacing, color);
        y += lineHeight;
    }
    return y;
}
