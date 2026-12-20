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
    static const char* names[5] = {
        "DUNGEON CELL", "LEFT CORRIDOR", "IRON GRATE", "RIGHT CATACOMB", "REAR ALCOVE"
    };
    int idx = static_cast<int>(view);
    return (idx >= 0 && idx < 5) ? names[idx] : "";
}

const char* entryName(int entry) {
    static const char* names[4] = {"LEFT CORRIDOR", "IRON GRATE", "RIGHT CATACOMB", "REAR ALCOVE"};
    return (entry >= 0 && entry < 3) ? names[entry] : names[3];
}

// raylib pan: 1.0 is the left ear, 0.0 the right
float entryPan(int entry, RoomView current) {
    if (entryToView(entry) == current) return PAN_CENTER;
    if (entry == 0) return PAN_LEFT;
    if (entry == 2) return PAN_RIGHT;
    return PAN_CENTER;
}

}
