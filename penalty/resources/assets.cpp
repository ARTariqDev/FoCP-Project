#include "../internal.hpp"

#include <cstdio>
#include <cstring>

namespace {

// the game can be started from the repo root or from inside penalty/
bool findFile(const char* rel, char* out, size_t size) {
    std::snprintf(out, size, "penalty/%s", rel);
    if (FileExists(out)) return true;
    std::snprintf(out, size, "%s", rel);
    return FileExists(out);
}

Texture2D loadTex(const char* rel, bool* ok) {
    char path[256];
    *ok = false;
    if (!findFile(rel, path, sizeof(path))) return Texture2D{};

    Texture2D tex = LoadTexture(path);
    if (tex.id == 0) return Texture2D{};

    SetTextureFilter(tex, TEXTURE_FILTER_POINT);   // keep the pixel art sharp
    *ok = true;
    return tex;
}

Sound loadSfx(const char* rel) {
    char path[256];
    if (!findFile(rel, path, sizeof(path))) return Sound{};
    return LoadSound(path);
}

void freeSfx(Sound& snd) {
    if (snd.frameCount > 0) UnloadSound(snd);
    snd = Sound{};
}

}

void LoadPenaltyAssets(PenaltyAssets* a) {
    if (a == nullptr) return;
    std::memset(a, 0, sizeof(PenaltyAssets));

    // same order as the RoomView enum
    const char* views[5] = { "dungeon_center", "dungeon_left", "dungeon_grate",
                             "dungeon_right", "dungeon_rear" };
    const char* faces[PENALTY_FACE_VARIANTS] = { "face_hollow", "face_splitjaw", "face_watcher" };
    char rel[64];

    for (int i = 0; i < 5; i++) {
        std::snprintf(rel, sizeof(rel), "assets/%s.png", views[i]);
        a->viewTextures[i] = loadTex(rel, &a->hasViewTexture[i]);
    }
    for (int i = 0; i < PENALTY_FACE_VARIANTS; i++) {
        std::snprintf(rel, sizeof(rel), "assets/%s.png", faces[i]);
        a->faceTextures[i] = loadTex(rel, &a->hasFaceTexture[i]);
    }
    a->jumpscareTexture = loadTex("assets/jumpscare.png", &a->hasJumpscareTexture);
    penalty::loadFonts(*a);

    a->audioReady = IsAudioDeviceReady();
    if (a->audioReady) {
        a->sfxAmbient     = loadSfx("sounds/ambient_drone.wav");
        a->sfxFootsteps   = loadSfx("sounds/footsteps_creak.wav");
        a->sfxBreathing   = loadSfx("sounds/breathing.wav");
        a->sfxChainRattle = loadSfx("sounds/chain_rattle.wav");
        a->sfxBoneShift   = loadSfx("sounds/bone_shift.wav");
        a->sfxDoorMove    = loadSfx("sounds/door_move.wav");
        a->sfxFlashBurst  = loadSfx("sounds/flash_burst.wav");
        a->sfxEmptyClick  = loadSfx("sounds/empty_click.wav");
        a->sfxRepelShriek = loadSfx("sounds/repel_shriek.wav");
        a->sfxHeartbeat   = loadSfx("sounds/heartbeat.wav");
        a->sfxJumpscare   = loadSfx("sounds/jumpscare.wav");
        a->sfxDawnChime   = loadSfx("sounds/dawn_chime.wav");
    }

    a->loaded = true;
}

void UnloadPenaltyAssets(PenaltyAssets* a) {
    if (a == nullptr || !a->loaded) return;

    for (int i = 0; i < 5; i++) {
        if (a->hasViewTexture[i]) UnloadTexture(a->viewTextures[i]);
        a->hasViewTexture[i] = false;
    }
    for (int i = 0; i < PENALTY_FACE_VARIANTS; i++) {
        if (a->hasFaceTexture[i]) UnloadTexture(a->faceTextures[i]);
        a->hasFaceTexture[i] = false;
    }
    if (a->hasJumpscareTexture) UnloadTexture(a->jumpscareTexture);
    a->hasJumpscareTexture = false;
    penalty::unloadFonts(*a);

    if (a->audioReady && IsAudioDeviceReady()) {
        freeSfx(a->sfxAmbient);
        freeSfx(a->sfxFootsteps);
        freeSfx(a->sfxBreathing);
        freeSfx(a->sfxChainRattle);
        freeSfx(a->sfxBoneShift);
        freeSfx(a->sfxDoorMove);
        freeSfx(a->sfxFlashBurst);
        freeSfx(a->sfxEmptyClick);
        freeSfx(a->sfxRepelShriek);
        freeSfx(a->sfxHeartbeat);
        freeSfx(a->sfxJumpscare);
        freeSfx(a->sfxDawnChime);
    }

    a->loaded = false;
}
