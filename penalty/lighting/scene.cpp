#include "../internal.hpp"

#include <cmath>

namespace penalty {

static void drawBackground(const PenaltyState& s, const PenaltyAssets* a) {
    float sw = (float)s.screenWidth;
    float sh = (float)s.screenHeight;

    // drawn a little larger than the window so the parallax never shows an edge
    Rectangle dst = { -BG_OVERSCAN_X + s.lookOffset.x + s.currentShakeOffset.x,
                      -BG_OVERSCAN_Y + s.lookOffset.y + s.currentShakeOffset.y,
                      sw + BG_OVERSCAN_X * 2.0f, sh + BG_OVERSCAN_Y * 2.0f };

    int v = (int)s.currentView;
    if (a != nullptr && a->hasViewTexture[v]) {
        Texture2D tex = a->viewTextures[v];
        DrawTexturePro(tex, Rectangle{ 0, 0, (float)tex.width, (float)tex.height }, dst,
                       Vector2{ 0, 0 }, 0.0f, WHITE);
    } else {
        // missing image, show a plain frame instead of crashing
        ClearBackground(Color{ 28, 28, 34, 255 });
        DrawRectangleLinesEx(Rectangle{ sw * 0.25f, sh * 0.15f, sw * 0.50f, sh * 0.70f }, 4.0f, Color{ 78, 72, 70, 255 });
    }
}

// from inside the cell you only see faces peeking out of the passages
static void drawPeekingFaces(const PenaltyState& s, const PenaltyAssets* a) {
    if (a == nullptr) return;

    for (int e = 0; e < 3; e++) {
        const GuiltThreat& t = s.threats[e];
        if (!t.active || t.status != THREAT_APPROACHING || !a->hasFaceTexture[t.variant]) continue;

        float progress = clampf(t.timer / t.breakInDuration, 0.0f, 1.0f);
        if (progress < PEEK_START_PROGRESS) continue;
        float vis = (progress - PEEK_START_PROGRESS) / (1.0f - PEEK_START_PROGRESS);

        Rectangle zone = cellHotspot(e, s.screenWidth, s.screenHeight);
        float cx = zone.x + zone.width * (e == 0 ? 0.62f : e == 2 ? 0.38f : 0.50f) + s.lookOffset.x;
        float cy = zone.y + zone.height * 0.44f + s.lookOffset.y;
        float size = lerpf(78.0f, 138.0f, vis);

        Texture2D tex = a->faceTextures[t.variant];
        DrawTexturePro(tex, Rectangle{ 0, 0, (float)tex.width, (float)tex.height },
                       Rectangle{ cx, cy, size, size }, Vector2{ size * 0.5f, size * 0.5f }, 0.0f,
                       withAlpha(Color{ 160, 150, 150, 255 }, vis * 0.9f));
    }
}

static void drawFaceInPassage(const PenaltyState& s, const PenaltyAssets* a) {
    int entry = (int)s.currentView - 1;
    const GuiltThreat& t = s.threats[entry];
    if (!t.active) return;

    bool repelled = (t.status == THREAT_REPELLED);
    float progress, alpha;
    if (repelled) {
        // flung back into the dark while fading out
        float r = clampf(t.timer / t.repelDuration, 0.0f, 1.0f);
        progress = 0.75f * (1.0f - r);
        alpha = 1.0f - r;
    } else {
        progress = clampf(t.timer / t.breakInDuration, 0.0f, 1.0f);
        alpha = clampf(0.40f + progress * 0.60f, 0.0f, 1.0f);
    }

    float size = 200.0f;
    Vector2 pos = monsterPos(s, entry, progress, &size);

    // shakes more the closer it gets
    float jitter = repelled ? MONSTER_JITTER_REPEL : MONSTER_JITTER_BASE + progress * MONSTER_JITTER_GROWTH;
    pos.x += sinf(s.totalElapsed * 38.0f + t.jitterSeed) * jitter;
    pos.y += cosf(s.totalElapsed * 47.0f + t.jitterSeed) * jitter * 0.65f;

    if (a != nullptr && a->hasFaceTexture[t.variant]) {
        Texture2D tex = a->faceTextures[t.variant];
        Color tint = repelled ? Color{ 255, 252, 230, 255 } : Color{ 240, 234, 234, 255 };
        DrawTexturePro(tex, Rectangle{ 0, 0, (float)tex.width, (float)tex.height },
                       Rectangle{ pos.x, pos.y, size, size }, Vector2{ size * 0.5f, size * 0.5f }, 0.0f,
                       withAlpha(tint, alpha));
    } else {
        // no sprite loaded, plain circle with red eyes
        DrawCircleV(pos, size * 0.35f, withAlpha(RAYWHITE, alpha));
        DrawCircleV(Vector2{ pos.x - size * 0.12f, pos.y - size * 0.08f }, size * 0.06f, RED);
        DrawCircleV(Vector2{ pos.x + size * 0.12f, pos.y - size * 0.08f }, size * 0.06f, RED);
    }
}

void drawScene(const PenaltyState& s, const PenaltyAssets* a) {
    drawBackground(s, a);

    if (s.currentView == VIEW_CELL) drawPeekingFaces(s, a);
    else                            drawFaceInPassage(s, a);

    for (int i = 0; i < PENALTY_MAX_PARTICLES; i++) {
        const PenaltyParticle& p = s.particles[i];
        if (!p.active) continue;
        float fade = clampf(p.life / p.maxLife, 0.0f, 1.0f);
        DrawCircleV(p.pos, p.size * fade, withAlpha(p.color, fade));
    }
}

}
