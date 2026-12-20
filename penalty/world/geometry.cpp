#include "../internal.hpp"

namespace penalty {

// Where a monster is drawn while it creeps down its passage.
// progress goes 0 (far away in the dark) to 1 (in your face).
Vector2 monsterPos(const PenaltyState& s, int entry, float progress, float* size) {
    const float sw = (float)s.screenWidth;
    const float sh = (float)s.screenHeight;
    float p = clampf(progress, 0.0f, 1.0f);
    float depth = p * p * 0.42f + p * 0.58f;   // eases in so it grows faster near the end

    Vector2 pos = { sw * 0.5f, sh * 0.5f };
    float sz = lerpf(MONSTER_SIZE_FAR, MONSTER_SIZE_NEAR, depth);

    switch (entry) {
        case 0:   // left corridor, the tunnel vanishes a bit right of centre
            pos.x = lerpf(sw * 0.60f, sw * 0.52f, depth);
            pos.y = lerpf(sh * 0.48f, sh * 0.54f, depth);
            sz    = lerpf(MONSTER_SIZE_FAR - 5.0f, MONSTER_SIZE_NEAR, depth);
            break;
        case 1:   // behind the iron grate
            pos.y = lerpf(sh * 0.46f, sh * 0.52f, depth);
            sz    = lerpf(MONSTER_SIZE_FAR + 20.0f, MONSTER_SIZE_NEAR - 20.0f, depth);
            break;
        case 2:   // right catacomb, tunnel is left of centre
            pos.x = lerpf(sw * 0.34f, sw * 0.48f, depth);
            pos.y = lerpf(sh * 0.48f, sh * 0.54f, depth);
            sz    = lerpf(MONSTER_SIZE_FAR - 5.0f, MONSTER_SIZE_NEAR, depth);
            break;
        default:  // rear alcove
            pos.y = lerpf(sh * 0.44f, sh * 0.51f, depth);
            sz    = lerpf(MONSTER_SIZE_FAR + 15.0f, MONSTER_SIZE_NEAR + 10.0f, depth);
            break;
    }

    pos.x += s.lookOffset.x + s.currentShakeOffset.x;
    pos.y += s.lookOffset.y + s.currentShakeOffset.y;

    if (size != nullptr) *size = sz;
    return pos;
}

// clickable areas in the cell view, entry 3 is the bar at the bottom
Rectangle cellHotspot(int entry, int sw, int sh) {
    switch (entry) {
        case 0:  return Rectangle{ sw * 0.05f, sh * 0.14f, sw * 0.21f, sh * 0.72f };
        case 1:  return Rectangle{ sw * 0.37f, sh * 0.22f, sw * 0.26f, sh * 0.58f };
        case 2:  return Rectangle{ sw * 0.74f, sh * 0.14f, sw * 0.21f, sh * 0.72f };
        default: return backBar(sw, sh);
    }
}

Rectangle backBar(int sw, int sh) {
    return Rectangle{ sw * 0.26f, sh * 0.87f, sw * 0.48f, sh * 0.10f };
}

}
