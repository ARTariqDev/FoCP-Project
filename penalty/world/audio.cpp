#include "../internal.hpp"

#include <cstdio>

namespace penalty {

void playSfx(const PenaltyAssets* a, Sound snd, float volume, float pan, float pitch) {
    if (a == nullptr || !a->audioReady || snd.frameCount == 0) return;
    SetSoundVolume(snd, clampf(volume, 0.0f, 1.0f));
    SetSoundPan(snd, clampf(pan, 0.05f, 0.95f));
    SetSoundPitch(snd, pitch);
    PlaySound(snd);
}

// small subtitle at the top so the sounds are readable without headphones
void setCue(PenaltyState& s, const char* msg, Color col, float seconds) {
    std::snprintf(s.audioCueText, sizeof(s.audioCueText), "%s", msg);
    s.audioCueColor = col;
    s.audioCueTimer = seconds;
}

void playApproachCue(PenaltyState& s, const PenaltyAssets* a, int entry, float intensity) {
    float pan = entryPan(entry, s.currentView);
    float vol = VOL_APPROACH_BASE + VOL_APPROACH_SCALE * intensity;
    Color amber = { 235, 185, 115, 255 };

    switch (entry) {
        case 0:
            playSfx(a, a->sfxFootsteps, vol, pan, randf(0.90f, 1.04f));
            setCue(s, "[Heavy footsteps in the LEFT CORRIDOR...]", amber);
            break;
        case 1:
            playSfx(a, a->sfxChainRattle, vol, pan, randf(0.94f, 1.08f));
            setCue(s, "[Chains rattling at the IRON GRATE...]", amber);
            break;
        case 2:
            playSfx(a, a->sfxFootsteps, vol, pan, randf(0.88f, 1.02f));
            setCue(s, "[Footsteps scraping in the RIGHT CATACOMB...]", amber);
            break;
        default:
            playSfx(a, a->sfxBoneShift, vol, pan, randf(0.88f, 1.02f));
            setCue(s, "[Bones shifting in the REAR ALCOVE...]", amber);
            break;
    }
}

}
