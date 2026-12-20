#include "assets.hpp"
#include "helpers.hpp"

#include <cmath>

// Pitch and distance feel
const float FOOTSTEP_PITCH_MIN = 0.93f;
const int FOOTSTEP_PITCH_JITTER = 14;
const float MONSTER_VOL_MIN = 0.14f;
const float MONSTER_VOL_RANGE = 0.84f;
const float MONSTER_VOL_CURVE = 1.15f;
const float MONSTER_PITCH_MIN = 0.92f;
const int MONSTER_PITCH_JITTER = 14;

static Texture2D createLanternOverlay(int size) {
    Image img = GenImageColor(size, size, BLANK);
    float center = size * 0.5f;

    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            float dx = (x + 0.5f - center) / center;
            float dy = (y + 0.5f - center) / center;
            float dist = sqrtf(dx * dx + dy * dy);
            float t = clampf((dist - LANTERN_CLEAR_RADIUS) / LANTERN_FALLOFF_WIDTH, 0.0f, 1.0f);
            float smooth = t * t * (3.0f - 2.0f * t);
            Color pixel = DARKNESS_EDGE;
            pixel.a = (unsigned char)(smooth * LANTERN_MAX_DARKNESS);
            ImageDrawPixel(&img, x, y, pixel);
        }
    }

    Texture2D tex = LoadTextureFromImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    UnloadImage(img);
    return tex;
}

MazeTextures loadMazeTextures() {
    MazeTextures tex;
    tex.wall = LoadOptionalTexture("maze/assets/wall.png");
    tex.floor = LoadOptionalTexture("maze/assets/floor.png");
    tex.chest = LoadOptionalTexture("maze/assets/chest.png");
    tex.exit = LoadOptionalTexture("maze/assets/exit.png");
    tex.torchSheet = LoadOptionalTexture("maze/assets/torch_sheet.png");
    tex.bloodStain = LoadOptionalTexture("maze/assets/blood_stain.png");
    tex.bones = LoadOptionalTexture("maze/assets/bones.png");
    tex.cobweb = LoadOptionalTexture("maze/assets/cobweb.png");
    tex.chains = LoadOptionalTexture("maze/assets/chains.png");
    tex.playerSheet = LoadOptionalTexture("assets/player_sheet.png");
    tex.playerRunSheet = LoadOptionalTexture("assets/player_run_sheet.png");
    tex.lure = LoadOptionalTexture("assets/lure.png");

    // Stage 0 (Levels 1-2) keeps the original monster; stages 1-4 reveal Clara.
    tex.monsterSheets[0] = LoadOptionalTexture("monster/assets/monster_sheet.png");
    tex.jumpscare1[0] = LoadOptionalTexture("monster/assets/jumpscare_1.png");
    tex.jumpscare2[0] = LoadOptionalTexture("monster/assets/jumpscare_2.png");
    for (int i = 1; i < MONSTER_STAGE_COUNT; i++) {
        int stage = i + 1;
        tex.monsterSheets[i] = LoadOptionalTexture(TextFormat("monster/assets/monster_stage_%d.png", stage));
        tex.jumpscare1[i] = LoadOptionalTexture(TextFormat("monster/assets/jumpscare_stage_%d.png", stage));
        tex.jumpscare2[i] = tex.jumpscare1[i];
    }

    tex.lanternOverlay = createLanternOverlay(LANTERN_TEX_SIZE);
    return tex;
}

void unloadMazeTextures(MazeTextures& tex) {
    Texture2D* single[] = {
        &tex.wall, &tex.floor, &tex.chest, &tex.exit, &tex.torchSheet,
        &tex.bloodStain, &tex.bones, &tex.cobweb, &tex.chains,
        &tex.playerSheet, &tex.playerRunSheet, &tex.lure, &tex.lanternOverlay
    };
    for (Texture2D* t : single) {
        if (t->id > 0) UnloadTexture(*t);
    }
    for (int i = 0; i < MONSTER_STAGE_COUNT; i++) {
        if (tex.monsterSheets[i].id > 0) UnloadTexture(tex.monsterSheets[i]);
        if (tex.jumpscare1[i].id > 0) UnloadTexture(tex.jumpscare1[i]);
        if (i == 0 && tex.jumpscare2[0].id > 0) UnloadTexture(tex.jumpscare2[0]);
    }
}

MazeAudio loadMazeAudio() {
    MazeAudio audio;
    for (int i = 0; i < STEP_SOUND_COUNT; i++) {
        int n = i + 1;
        audio.walkSteps[i] = LoadOptionalSound(TextFormat("assets/sfx/walk_%d.wav", n), VOL_WALK_STEP);
        audio.runSteps[i] = LoadOptionalSound(TextFormat("assets/sfx/run_%d.wav", n), VOL_RUN_STEP);
        audio.monsterSteps[i] = LoadOptionalSound(TextFormat("assets/sfx/monster_step_%d.wav", n), VOL_MONSTER_STEP);
    }

    audio.exhaustedSfx = LoadOptionalSound("assets/sfx/exhausted.wav", VOL_EXHAUSTED);
    audio.wallBump = LoadOptionalSound("assets/sfx/wall_bump.wav", VOL_WALL_BUMP);
    audio.doorLocked = LoadOptionalSound("assets/sfx/door_locked.wav", VOL_DOOR_LOCKED);
    audio.doorUnlock = LoadOptionalSound("assets/sfx/door_unlock.wav", VOL_DOOR_UNLOCK);
    audio.chestOpen = LoadOptionalSound("assets/sfx/chest_open.wav", VOL_CHEST_OPEN);
    audio.exitEscape = LoadOptionalSound("assets/sfx/exit_escape.wav", VOL_EXIT_ESCAPE);
    audio.lureActive = LoadOptionalSound("assets/sfx/lure_active.wav", VOL_LURE_ACTIVE);
    audio.chaseSting = LoadOptionalSound("assets/sfx/chase_sting.wav", VOL_CHASE_STING);
    audio.heartbeat = LoadOptionalSound("assets/sfx/heartbeat.wav", VOL_HEARTBEAT);
    audio.jumpscare = LoadOptionalSound("assets/sfx/jumpscare.wav", VOL_JUMPSCARE);
    audio.levelClear = LoadOptionalSound("assets/sfx/level_clear.wav", VOL_LEVEL_CLEAR);

    audio.ambience = LoadOptionalMusic("assets/sfx/ambience.wav", VOL_AMBIENCE, true);
    if (audio.ambience.stream.buffer != nullptr) PlayMusicStream(audio.ambience);
    return audio;
}

void unloadMazeAudio(MazeAudio& audio) {
    for (int i = 0; i < STEP_SOUND_COUNT; i++) {
        UnloadSound(audio.walkSteps[i]);
        UnloadSound(audio.runSteps[i]);
        UnloadSound(audio.monsterSteps[i]);
    }
    Sound* all[] = {
        &audio.exhaustedSfx, &audio.wallBump, &audio.doorLocked, &audio.doorUnlock,
        &audio.chestOpen, &audio.exitEscape, &audio.lureActive, &audio.chaseSting,
        &audio.heartbeat, &audio.jumpscare, &audio.levelClear
    };
    for (Sound* s : all) {
        if (s->frameCount > 0) UnloadSound(*s);
    }
    if (audio.ambience.stream.buffer != nullptr) {
        StopMusicStream(audio.ambience);
        UnloadMusicStream(audio.ambience);
    }
}

void playFootstep(MazeAudio& audio, int& stepCounter, bool sprinting) {
    Sound& step = (sprinting ? audio.runSteps : audio.walkSteps)[stepCounter++ % STEP_SOUND_COUNT];
    SetSoundVolume(step, sprinting ? VOL_RUN_STEP : VOL_WALK_STEP);
    SetSoundPitch(step, FOOTSTEP_PITCH_MIN + GetRandomValue(0, FOOTSTEP_PITCH_JITTER) * 0.01f);
    PlaySound(step);
}

void playMonsterStep(MazeAudio& audio, int& monsterStepCounter,
                     Vector2 monsterPos, Vector2 playerPos, float distTiles) {
    Sound& step = audio.monsterSteps[monsterStepCounter++ % STEP_SOUND_COUNT];
    float proximity = clampf(1.0f - distTiles / MONSTER_STEP_HEAR_TILES, 0.0f, 1.0f);
    float volume = MONSTER_VOL_MIN + MONSTER_VOL_RANGE * powf(proximity, MONSTER_VOL_CURVE);
    float pan = clampf((monsterPos.x - playerPos.x) / (TILE_SIZE * MONSTER_PAN_RANGE_TILES),
                       -MONSTER_PAN_MAX, MONSTER_PAN_MAX);
    SetSoundVolume(step, volume);
    setSoundPanCompat(step, pan);
    SetSoundPitch(step, MONSTER_PITCH_MIN + GetRandomValue(0, MONSTER_PITCH_JITTER) * 0.01f);
    PlaySound(step);
}
