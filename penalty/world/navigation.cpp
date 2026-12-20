#include "../internal.hpp"

namespace penalty {

void switchView(PenaltyState& s, const PenaltyAssets* a, RoomView target) {
    if (s.currentView == target && s.pendingView == target) return;
    s.pendingView = target;
    s.viewTransitionTimer = s.viewTransitionMax;
    playSfx(a, a->sfxDoorMove, VOL_DOOR_MOVE, PAN_CENTER, randf(0.92f, 1.08f));
}

// toggles between a passage and the cell
static void toggle(PenaltyState& s, const PenaltyAssets* a, RoomView view) {
    switchView(s, a, s.currentView == view ? VIEW_CELL : view);
}

// Keyboard and mouse movement between views. Returns true if the left click
// was used for moving, so it doesn't also fire the flashlight.
bool updateNavigation(PenaltyState& s, const PenaltyAssets* a) {
    if (s.viewTransitionTimer > VIEW_INPUT_LOCK_SEC) return false;

    bool ctrlHeld = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))       toggle(s, a, VIEW_LEFT_CORRIDOR);
    else if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))    toggle(s, a, VIEW_IRON_GRATE);
    else if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) toggle(s, a, VIEW_RIGHT_CATACOMB);
    else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) {
        // from the cell turn around, from anywhere else step back
        switchView(s, a, s.currentView == VIEW_CELL ? VIEW_REAR_ALCOVE : VIEW_CELL);
    }
    else if ((!ctrlHeld && IsKeyPressed(KEY_Q)) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        if (s.currentView != VIEW_CELL) switchView(s, a, VIEW_CELL);
    }

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return false;
    Vector2 mouse = GetMousePosition();

    if (s.currentView != VIEW_CELL) {
        if (!CheckCollisionPointRec(mouse, backBar(s.screenWidth, s.screenHeight))) return false;
        switchView(s, a, VIEW_CELL);
        return true;
    }

    for (int e = 0; e < PENALTY_NUM_ENTRIES; e++) {
        if (CheckCollisionPointRec(mouse, cellHotspot(e, s.screenWidth, s.screenHeight))) {
            switchView(s, a, entryToView(e));
            return true;
        }
    }
    return false;
}

}
