#include "../internal.hpp"

#include <cmath>

namespace penalty {

void spawnParticles(PenaltyState& s, Vector2 origin, int count, Color col) {
    int made = 0;
    for (int i = 0; i < PENALTY_MAX_PARTICLES && made < count; i++) {
        PenaltyParticle& p = s.particles[i];
        if (p.active) continue;

        float angle = randf(0.0f, 6.2832f);
        float speed = randf(PARTICLE_SPEED_MIN, PARTICLE_SPEED_MAX);
        p.active  = true;
        p.pos     = origin;
        p.vel     = Vector2{ cosf(angle) * speed, sinf(angle) * speed };
        p.maxLife = randf(PARTICLE_LIFE_MIN, PARTICLE_LIFE_MAX);
        p.life    = p.maxLife;
        p.size    = randf(PARTICLE_SIZE_MIN, PARTICLE_SIZE_MAX);
        p.color   = col;
        made++;
    }
}

static int countApproaching(const PenaltyState& s) {
    int n = 0;
    for (int i = 0; i < PENALTY_NUM_ENTRIES; i++) {
        if (s.threats[i].active && s.threats[i].status == THREAT_APPROACHING) n++;
    }
    return n;
}

// Picks a free passage. Mostly one the player isn't looking at, that's where the scare is.
void trySpawnThreat(PenaltyState& s, const PenaltyAssets* a) {
    if (countApproaching(s) >= s.config.maxConcurrentThreats) return;

    int free[PENALTY_NUM_ENTRIES], hidden[PENALTY_NUM_ENTRIES];
    int nFree = 0, nHidden = 0;
    for (int i = 0; i < PENALTY_NUM_ENTRIES; i++) {
        if (s.threats[i].active) continue;
        free[nFree++] = i;
        if (entryToView(i) != s.currentView) hidden[nHidden++] = i;
    }
    if (nFree == 0) return;

    int entry = (nHidden > 0 && GetRandomValue(0, 100) < HIDDEN_SPAWN_CHANCE_PCT)
        ? hidden[GetRandomValue(0, nHidden - 1)]
        : free[GetRandomValue(0, nFree - 1)];

    GuiltThreat& t = s.threats[entry];
    t = GuiltThreat{};
    t.active          = true;
    t.status          = THREAT_APPROACHING;
    t.entryIndex      = entry;
    t.variant         = GetRandomValue(0, PENALTY_FACE_VARIANTS - 1);
    t.breakInDuration = randf(s.config.breakInDurationMin, s.config.breakInDurationMax);
    t.repelDuration   = REPEL_ANIM_DURATION;
    t.jitterSeed      = randf(0.0f, 100.0f);

    playApproachCue(s, a, entry, 0.25f);
}

// Only the passage the player is currently looking down can be hit.
void triggerFlash(PenaltyState& s, const PenaltyAssets* a) {
    if (s.flashCooldownTimer > 0.0f) {
        playSfx(a, a->sfxEmptyClick, VOL_EMPTY_CLICK, PAN_CENTER);
        return;
    }

    s.flashCooldownTimer   = s.config.flashCooldown;
    s.flashVisualTimer     = s.flashVisualMax;
    s.flashGlareAlpha      = FLASH_GLARE_START;
    s.flashesFired++;
    s.screenShakeTimer     = SHAKE_FLASH_SEC;
    s.screenShakeIntensity = SHAKE_FLASH_POWER;
    playSfx(a, a->sfxFlashBurst, VOL_FLASH_BURST, PAN_CENTER, randf(0.96f, 1.04f));

    if (s.currentView == VIEW_CELL) return;
    GuiltThreat& t = s.threats[s.currentView - 1];
    if (!t.active || t.status != THREAT_APPROACHING) return;

    float size = 200.0f;
    float progress = clampf(t.timer / t.breakInDuration, 0.0f, 1.0f);
    Vector2 pos = monsterPos(s, t.entryIndex, progress, &size);

    float dx = s.beamPos.x - pos.x;
    float dy = s.beamPos.y - pos.y;
    float reach = s.config.burstBeamRadius * FLASH_HIT_BEAM_MULT + size * FLASH_HIT_SIZE_MULT;
    if (sqrtf(dx * dx + dy * dy) > reach) return;

    t.status = THREAT_REPELLED;
    t.timer  = 0.0f;
    s.facesRepelled++;
    s.screenShakeTimer     = SHAKE_REPEL_SEC;
    s.screenShakeIntensity = SHAKE_REPEL_POWER;

    spawnParticles(s, pos, PARTICLE_REPEL_LIGHT, Color{ 255, 240, 200, 235 });
    spawnParticles(s, pos, PARTICLE_REPEL_BLOOD, Color{ 200, 42, 42, 220 });
    playSfx(a, a->sfxRepelShriek, VOL_REPEL_SHRIEK, PAN_CENTER, randf(0.94f, 1.08f));
    setCue(s, "[IT SHRIEKS AND RETREATS INTO THE SHADOWS!]", Color{ 170, 240, 185, 255 }, CUE_REPEL_SEC);
}

}
