#include "../internal.hpp"

namespace penalty {

// clickable doorways in the cell, plus the bar at the bottom for stepping back
static void drawNavPrompts(const PenaltyState& s, const PenaltyAssets* a) {
    const int sw = s.screenWidth;
    const int sh = s.screenHeight;
    Vector2 mouse = GetMousePosition();

    if (s.currentView == VIEW_CELL) {
        const char* labels[4] = { "[A] LEFT CORRIDOR", "[W] IRON GRATE",
                                  "[D] RIGHT CATACOMB", "[S] TURN TO REAR ALCOVE" };
        for (int e = 0; e < PENALTY_NUM_ENTRIES; e++) {
            Rectangle zone = cellHotspot(e, sw, sh);
            bool hover = CheckCollisionPointRec(mouse, zone);
            Color border = hover ? Color{ 255, 232, 170, 220 } : Color{ 165, 155, 145, 85 };

            if (e == 3) {
                DrawRectangleRec(zone, hover ? Color{ 45, 42, 46, 185 } : Color{ 18, 18, 24, 140 });
                DrawRectangleLinesEx(zone, 2.0f, border);
                float w = measureUiText(a, labels[e], 20.0f);
                drawUiText(a, labels[e], zone.x + (zone.width - w) * 0.5f, zone.y + zone.height * 0.34f, 20.0f,
                           hover ? Color{ 255, 240, 195, 255 } : Color{ 198, 192, 188, 210 });
            } else if (hover) {
                DrawRectangleLinesEx(zone, 2.0f, border);
                float w = measureUiText(a, labels[e], 19.0f);
                drawUiText(a, labels[e], zone.x + (zone.width - w) * 0.5f, zone.y + zone.height - 32.0f, 19.0f,
                           Color{ 255, 236, 180, 245 });
            }
        }
        return;
    }

    Rectangle bar = backBar(sw, sh);
    bool hover = CheckCollisionPointRec(mouse, bar);
    DrawRectangleRec(bar, hover ? Color{ 48, 44, 50, 195 } : Color{ 16, 16, 22, 145 });
    DrawRectangleLinesEx(bar, 2.0f, hover ? Color{ 255, 230, 170, 225 } : Color{ 140, 134, 130, 115 });
    const char* txt = "[S / RIGHT-CLICK]  STEP BACK TO DUNGEON CELL";
    float w = measureUiText(a, txt, 20.0f);
    drawUiText(a, txt, bar.x + (bar.width - w) * 0.5f, bar.y + bar.height * 0.34f, 20.0f,
               hover ? Color{ 255, 242, 200, 255 } : Color{ 200, 195, 195, 215 });
}

// ring around the cursor that fills while the flash recharges
static void drawReticle(const PenaltyState& s) {
    Vector2 mouse = GetMousePosition();
    float charge = (s.config.flashCooldown > 0.0f) ? 1.0f - s.flashCooldownTimer / s.config.flashCooldown : 1.0f;
    bool ready = (s.flashCooldownTimer <= 0.001f);
    Color col = ready ? Color{ 255, 242, 190, 230 } : Color{ 215, 105, 75, 215 };

    DrawCircleLines((int)mouse.x, (int)mouse.y, 16.0f, Color{ 95, 95, 105, 120 });
    DrawRing(mouse, 14.0f, 17.5f, -90.0f, -90.0f + 360.0f * charge, 24, col);
    DrawCircleV(mouse, ready ? 2.5f : 1.5f, col);
}

static void drawTopBar(const PenaltyState& s, const PenaltyAssets* a) {
    const int sw = s.screenWidth;
    DrawRectangle(0, 0, sw, 56, Color{ 8, 8, 12, 215 });
    DrawLine(0, 56, sw, 56, Color{ 82, 54, 56, 195 });

    int lvl = s.config.level;
    const char* tier = (lvl <= 2) ? "EARLY" : (lvl <= 4) ? "MID" : "LATE";
    drawUiText(a, TextFormat("NIGHT %d (%s)  |  %s", lvl, tier, viewName(s.currentView)),
               18.0f, 17.0f, 21.0f, Color{ 225, 218, 212, 255 });

    // clock runs 12 AM to 6 AM over the length of the shift
    float done = clampf(1.0f - s.shiftTimeRemaining / s.config.shiftDuration, 0.0f, 1.0f);
    int hour = (int)(done * 6.0f);
    const char* clock = TextFormat("%d:00 AM   (%.1fs)", hour == 0 ? 12 : hour, s.shiftTimeRemaining);
    drawCenteredText(a, clock, 7.0f, 25.0f, Color{ 255, 232, 180, 255 });

    int barX = (sw - 220) / 2;
    DrawRectangle(barX, 38, 220, 8, Color{ 34, 32, 40, 255 });
    DrawRectangle(barX, 38, (int)(220 * done), 8, Color{ 218, 168, 95, 255 });
    DrawRectangleLines(barX, 38, 220, 8, Color{ 110, 96, 86, 195 });

    const char* repelled = TextFormat("REPELLED: %d", s.facesRepelled);
    drawUiText(a, repelled, sw - measureUiText(a, repelled, 20.0f) - 20.0f, 7.0f, 20.0f, Color{ 218, 215, 215, 255 });

    bool ready = (s.flashCooldownTimer <= 0.001f);
    const char* flash = ready ? "FLASH READY [CLICK / SPACE]" : "RECHARGING FLASH...";
    drawUiText(a, flash, sw - measureUiText(a, flash, 15.0f) - 20.0f, 33.0f, 15.0f,
               ready ? Color{ 255, 236, 165, 255 } : Color{ 220, 110, 80, 255 });
}

static void drawSubtitle(const PenaltyState& s, const PenaltyAssets* a) {
    if (s.audioCueTimer <= 0.01f) return;

    float alpha = clampf(s.audioCueTimer / CUE_FADE_SEC, 0.0f, 1.0f);
    float w = measureUiText(a, s.audioCueText, 20.0f);
    float x = (s.screenWidth - w) * 0.5f - 16.0f;
    DrawRectangle((int)x, 66, (int)w + 32, 32, withAlpha(Color{ 10, 10, 14, 195 }, alpha));
    DrawRectangleLines((int)x, 66, (int)w + 32, 32, withAlpha(s.audioCueColor, alpha * 0.78f));
    drawUiText(a, s.audioCueText, x + 16.0f, 72.0f, 20.0f, withAlpha(s.audioCueColor, alpha));
}

void drawHud(const PenaltyState& s, const PenaltyAssets* a) {
    if (s.phase == PENALTY_PHASE_ACTIVE) {
        if (s.viewTransitionTimer <= VIEW_INPUT_LOCK_SEC) {
            drawNavPrompts(s, a);
            drawReticle(s);
        }
        drawSubtitle(s, a);
    }
    drawTopBar(s, a);

    const char* hint = "A: Left  |  W: Grate  |  D: Right  |  S: Alcove / Back  |  CLICK / SPACE: Flash  |  F1: Debug";
    drawCenteredText(a, hint, s.screenHeight - 20.0f, 14.0f, Color{ 150, 148, 155, 185 });
}

}
