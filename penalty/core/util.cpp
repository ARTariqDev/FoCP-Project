#include "../internal.hpp"
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmissing-field-initializers"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#include "raymath.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace penalty {

float clampf(float v, float lo, float hi) {
    return Clamp(v, lo, hi);
}

float lerpf(float a, float b, float t) {
    return Lerp(a, b, t);
}

float randf(float lo, float hi) {
    return lo + (hi - lo) * (GetRandomValue(0, 10000) / 10000.0f);
}

Color withAlpha(Color c, float scale) {
    return ColorAlpha(c, Clamp((c.a / 255.0f) * scale, 0.0f, 1.0f));
}

// DrawCircleGradient takes a Vector2 from raylib 6 onwards
void drawGlow(Vector2 center, float radius, Color inner, Color outer) {
#if defined(RAYLIB_VERSION_MAJOR) && (RAYLIB_VERSION_MAJOR >= 6)
    DrawCircleGradient(center, radius, inner, outer);
#else
    DrawCircleGradient((int)center.x, (int)center.y, radius, inner, outer);
#endif
}

RoomView entryToView(int entry) {
    return (RoomView)(entry + 1);
}

const char* viewName(RoomView view) {
    switch (view) {
        case VIEW_CELL:           return "DUNGEON CELL";
        case VIEW_LEFT_CORRIDOR:  return "LEFT CORRIDOR";
        case VIEW_IRON_GRATE:     return "IRON GRATE";
        case VIEW_RIGHT_CATACOMB: return "RIGHT CATACOMB";
        case VIEW_REAR_ALCOVE:    return "REAR ALCOVE";
    }
    return "";
}

const char* entryName(int entry) {
    switch (entry) {
        case 0:  return "LEFT CORRIDOR";
        case 1:  return "IRON GRATE";
        case 2:  return "RIGHT CATACOMB";
        default: return "REAR ALCOVE";
    }
}

// raylib pan: 1.0 is the left ear, 0.0 the right
float entryPan(int entry, RoomView current) {
    if (entryToView(entry) == current) return 0.5f;
    if (entry == 0) return 0.9f;
    if (entry == 2) return 0.1f;
    return 0.5f;
}

}
