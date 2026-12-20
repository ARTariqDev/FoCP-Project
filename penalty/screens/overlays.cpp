#include "../internal.hpp"

#include <cmath>

namespace penalty {

static void drawIntro(const PenaltyState& s, const PenaltyAssets* a) {
    float h = s.screenHeight * 0.5f;
    float fadeSpan = INTRO_DURATION - INTRO_FADE_START;
    float fade = (s.phaseTimer > INTRO_FADE_START) ? clampf(1.0f - (s.phaseTimer - INTRO_FADE_START) / fadeSpan, 0.0f, 1.0f) : 1.0f;
    DrawRectangle(0, 0, s.screenWidth, s.screenHeight, withAlpha(Color{ 6, 5, 8, 228 }, fade));

    drawCenteredText(a, "THE CONFESSOR CASTS YOU INTO THE DUNGEON", h - 88.0f, 40.0f,
                     withAlpha(Color{ 230, 58, 58, 255 }, fade), true);
    drawCenteredText(a, TextFormat("NIGHT WATCH PENALTY  -  LEVEL %d  (12:00 AM -> 6:00 AM)", s.config.level),
                     h - 26.0f, 24.0f, withAlpha(Color{ 245, 226, 185, 255 }, fade));
    drawCenteredText(a, "Listen for footsteps, chains and breathing. Check [A] Left, [W] Grate, [D] Right, [S] Rear.",
                     h + 18.0f, 20.0f, withAlpha(Color{ 205, 202, 200, 255 }, fade));
    drawCenteredText(a, "Aim the flashlight and CLICK / SPACE to flash whatever is coming.",
                     h + 48.0f, 20.0f, withAlpha(Color{ 255, 232, 165, 255 }, fade));
}

static void drawJumpscare(const PenaltyState& s, const PenaltyAssets* a) {
    int sw = s.screenWidth;
    int sh = s.screenHeight;

    bool strobe = ((int)(s.phaseTimer * JUMPSCARE_STROBE_HZ) % 2 == 0);
    DrawRectangle(0, 0, sw, sh, strobe ? Color{ 130, 10, 14, 255 } : Color{ 8, 5, 8, 255 });

    // the image lunges at the screen in the first quarter second
    float scale = lerpf(JUMPSCARE_SCALE_START, JUMPSCARE_SCALE_END, clampf(s.phaseTimer / JUMPSCARE_LUNGE_SEC, 0.0f, 1.0f));
    float w = sw * scale;
    float h = sh * scale;

    if (a != nullptr && a->hasJumpscareTexture) {
        Texture2D tex = a->jumpscareTexture;
        DrawTexturePro(tex, Rectangle{ 0, 0, (float)tex.width, (float)tex.height },
                       Rectangle{ (sw - w) / 2 + s.currentShakeOffset.x * 1.4f,
                                  (sh - h) / 2 + s.currentShakeOffset.y * 1.4f, w, h },
                       Vector2{ 0, 0 }, randf(-3.5f, 3.5f), WHITE);
    } else if (a != nullptr && a->hasFaceTexture[s.jumpscareVariant]) {
        Texture2D tex = a->faceTextures[s.jumpscareVariant];
        float size = sh * scale;
        DrawTexturePro(tex, Rectangle{ 0, 0, (float)tex.width, (float)tex.height },
                       Rectangle{ sw * 0.5f + s.currentShakeOffset.x, sh * 0.5f + s.currentShakeOffset.y, size, size },
                       Vector2{ size * 0.5f, size * 0.5f }, randf(-5.0f, 5.0f), WHITE);
    }

    // glitch bars
    for (int i = 0; i < 6; i++) {
        DrawRectangle(0, GetRandomValue(0, sh), sw, GetRandomValue(4, 18),
                      strobe ? Color{ 255, 30, 30, 95 } : Color{ 0, 0, 0, 140 });
    }
}

static void drawRetry(const PenaltyState& s, const PenaltyAssets* a) {
    float h = s.screenHeight * 0.5f;
    DrawRectangle(0, 0, s.screenWidth, s.screenHeight, Color{ 12, 4, 6, 236 });

    drawCenteredText(a, "YOUR SINS CONSUMED YOU", h - 104.0f, 54.0f, Color{ 235, 52, 52, 255 }, true);
    drawCenteredText(a, TextFormat("Ambushed from: %s", entryName(s.jumpscareEntry)),
                     h - 34.0f, 24.0f, Color{ 235, 160, 140, 255 });
    drawCenteredText(a, TextFormat("Time left: %.1fs   |   Repelled: %d   |   Attempt #%d",
                                   s.shiftTimeRemaining, s.facesRepelled, s.attemptCount),
                     h + 4.0f, 21.0f, Color{ 210, 198, 198, 255 });
    drawCenteredText(a, "[R / CLICK / SPACE]  RETRY", h + 56.0f, 26.0f, Color{ 255, 236, 182, 255 });
    drawCenteredText(a, "[ESC]  BACK TO MENU", h + 98.0f, 18.0f, Color{ 155, 145, 150, 220 });
}

static void drawVictory(const PenaltyState& s, const PenaltyAssets* a) {
    float h = s.screenHeight * 0.5f;
    float alpha = clampf(s.phaseTimer / VICTORY_FADE_SEC, 0.0f, 1.0f);
    DrawRectangle(0, 0, s.screenWidth, s.screenHeight, withAlpha(Color{ 18, 18, 22, 170 }, alpha));

    drawCenteredText(a, "6:00 AM", h - 126.0f, 72.0f, withAlpha(Color{ 255, 236, 170, 255 }, alpha), true);
    drawCenteredText(a, "DAWN REACHES THE DUNGEON - SURVIVED", h - 38.0f, 34.0f,
                     withAlpha(Color{ 235, 228, 218, 255 }, alpha), true);
    drawCenteredText(a, TextFormat("Level %d cleared   |   Repelled: %d   |   Flashes used: %d",
                                   s.config.level, s.facesRepelled, s.flashesFired),
                     h + 14.0f, 22.0f, withAlpha(Color{ 210, 210, 208, 255 }, alpha));
    drawCenteredText(a, "[ENTER / CLICK / SPACE]  NEXT LEVEL", h + 66.0f, 24.0f,
                     withAlpha(Color{ 180, 242, 195, 255 }, alpha));
}

void drawOverlays(const PenaltyState& s, const PenaltyAssets* a) {
    // black blink while moving between views
    if (s.viewTransitionTimer > 0.001f && s.phase == PENALTY_PHASE_ACTIVE) {
        float half = s.viewTransitionMax * 0.5f;
        float blink = clampf(1.0f - fabsf(s.viewTransitionTimer - half) / half, 0.0f, 1.0f) * 0.88f;
        DrawRectangle(0, 0, s.screenWidth, s.screenHeight, withAlpha(BLACK, blink));
    }

    switch (s.phase) {
        case PENALTY_PHASE_INTRO:     drawIntro(s, a);     break;
        case PENALTY_PHASE_JUMPSCARE: drawJumpscare(s, a); break;
        case PENALTY_PHASE_RETRY:     drawRetry(s, a);     break;
        case PENALTY_PHASE_VICTORY:   drawVictory(s, a);   break;
        default: break;
    }
}

}
