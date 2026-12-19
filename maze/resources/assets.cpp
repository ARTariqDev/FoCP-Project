#include "assets.hpp"

#include <cmath>
#include <string>

using namespace std;

// Pitch and distance feel
const float FOOTSTEP_PITCH_MIN = 0.93f;
const int FOOTSTEP_PITCH_JITTER = 14;
const float MONSTER_VOL_MIN = 0.14f;
const float MONSTER_VOL_RANGE = 0.84f;
const float MONSTER_VOL_CURVE = 1.15f;
const float MONSTER_PITCH_MIN = 0.92f;
const int MONSTER_PITCH_JITTER = 14;

static string resolveAssetPath(const string& path) {
    if (FileExists(path.c_str())) return path;
    string parentPath = "../" + path;
    if (FileExists(parentPath.c_str())) return parentPath;
    return path;
}

static Texture2D loadSprite(const string& path, int filter = TEXTURE_FILTER_POINT) {
    Texture2D tex = LoadTexture(resolveAssetPath(path).c_str());
    SetTextureFilter(tex, filter);
    return tex;
}

static Sound loadSfx(const string& path, float volume) {
    Sound sfx = LoadSound(resolveAssetPath(path).c_str());
    SetSoundVolume(sfx, volume);
    return sfx;
}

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
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    UnloadImage(img);
    return tex;
}

MazeTextures loadMazeTextures() {
    MazeTextures tex;
    tex.wall = loadSprite("maze/assets/wall.png");
    tex.floor = loadSprite("maze/assets/floor.png");
    tex.chest = loadSprite("maze/assets/chest.png");
    tex.exit = loadSprite("maze/assets/exit.png");
    tex.torchSheet = loadSprite("maze/assets/torch_sheet.png");
    tex.bloodStain = loadSprite("maze/assets/blood_stain.png");
    tex.bones = loadSprite("maze/assets/bones.png");
    tex.cobweb = loadSprite("maze/assets/cobweb.png");
    tex.chains = loadSprite("maze/assets/chains.png");
    tex.playerSheet = loadSprite("assets/player_sheet.png");
    tex.playerRunSheet = loadSprite("assets/player_run_sheet.png");
    tex.lure = loadSprite("assets/lure.png");

    // Stage 0 (Levels 1-2) keeps the original monster sprites.
    // Stages 1-4 (Levels 3-10) gradually reveal Clara's human form.
    const char* sheetPaths[MONSTER_STAGE_COUNT] = {
        "monster/assets/monster_sheet.png",
        "monster/assets/monster_stage_2.png",
        "monster/assets/monster_stage_3.png",
        "monster/assets/monster_stage_4.png",
        "monster/assets/monster_stage_5.png"
    };
    const char* scare1Paths[MONSTER_STAGE_COUNT] = {
        "monster/assets/jumpscare_1.png",
        "monster/assets/jumpscare_stage_2.png",
        "monster/assets/jumpscare_stage_3.png",
        "monster/assets/jumpscare_stage_4.png",
        "monster/assets/jumpscare_stage_5.png"
    };
    const char* scare2Paths[MONSTER_STAGE_COUNT] = {
        "monster/assets/jumpscare_2.png",
        "monster/assets/jumpscare_stage_2.png",
        "monster/assets/jumpscare_stage_3.png",
        "monster/assets/jumpscare_stage_4.png",
        "monster/assets/jumpscare_stage_5.png"
    };

    for (int i = 0; i < MONSTER_STAGE_COUNT; i++) {
        tex.monsterSheets[i] = loadSprite(sheetPaths[i], i == 0 ? TEXTURE_FILTER_POINT : TEXTURE_FILTER_BILINEAR);
        tex.jumpscare1[i] = loadSprite(scare1Paths[i], TEXTURE_FILTER_BILINEAR);
        tex.jumpscare2[i] = loadSprite(scare2Paths[i], TEXTURE_FILTER_BILINEAR);
    }

    tex.lanternOverlay = createLanternOverlay(LANTERN_TEX_SIZE);
    return tex;
}

void unloadMazeTextures(MazeTextures& tex) {
    UnloadTexture(tex.wall);
    UnloadTexture(tex.floor);
    UnloadTexture(tex.chest);
    UnloadTexture(tex.exit);
    UnloadTexture(tex.torchSheet);
    UnloadTexture(tex.bloodStain);
    UnloadTexture(tex.bones);
    UnloadTexture(tex.cobweb);
    UnloadTexture(tex.chains);
    UnloadTexture(tex.playerSheet);
    UnloadTexture(tex.playerRunSheet);
    for (int i = 0; i < MONSTER_STAGE_COUNT; i++) {
        UnloadTexture(tex.monsterSheets[i]);
        UnloadTexture(tex.jumpscare1[i]);
        UnloadTexture(tex.jumpscare2[i]);
    }
    UnloadTexture(tex.lure);
    UnloadTexture(tex.lanternOverlay);
}

MazeAudio loadMazeAudio() {
    MazeAudio audio;

    const char* walkPaths[STEP_SOUND_COUNT] = {
        "assets/sfx/walk_1.wav",
        "assets/sfx/walk_2.wav",
        "assets/sfx/walk_3.wav"
    };
    const char* runPaths[STEP_SOUND_COUNT] = {
        "assets/sfx/run_1.wav",
        "assets/sfx/run_2.wav",
        "assets/sfx/run_3.wav"
    };
    const char* monsterPaths[STEP_SOUND_COUNT] = {
        "assets/sfx/monster_step_1.wav",
        "assets/sfx/monster_step_2.wav",
        "assets/sfx/monster_step_3.wav"
    };

    for (int i = 0; i < STEP_SOUND_COUNT; i++) {
        audio.walkSteps[i] = loadSfx(walkPaths[i], VOL_WALK_STEP);
        audio.runSteps[i] = loadSfx(runPaths[i], VOL_RUN_STEP);
        audio.monsterSteps[i] = loadSfx(monsterPaths[i], VOL_MONSTER_STEP);
    }

    audio.exhaustedSfx = loadSfx("assets/sfx/exhausted.wav", VOL_EXHAUSTED);
    audio.wallBump = loadSfx("assets/sfx/wall_bump.wav", VOL_WALL_BUMP);
    audio.doorLocked = loadSfx("assets/sfx/door_locked.wav", VOL_DOOR_LOCKED);
    audio.doorUnlock = loadSfx("assets/sfx/door_unlock.wav", VOL_DOOR_UNLOCK);
    audio.chestOpen = loadSfx("assets/sfx/chest_open.wav", VOL_CHEST_OPEN);
    audio.exitEscape = loadSfx("assets/sfx/exit_escape.wav", VOL_EXIT_ESCAPE);
    audio.lureActive = loadSfx("assets/sfx/lure_active.wav", VOL_LURE_ACTIVE);
    audio.chaseSting = loadSfx("assets/sfx/chase_sting.wav", VOL_CHASE_STING);
    audio.heartbeat = loadSfx("assets/sfx/heartbeat.wav", VOL_HEARTBEAT);
    audio.jumpscare = loadSfx("assets/sfx/jumpscare.wav", VOL_JUMPSCARE);
    audio.levelClear = loadSfx("assets/sfx/level_clear.wav", VOL_LEVEL_CLEAR);
    audio.timerTick = loadSfx("assets/sfx/timer_tick.wav", VOL_TIMER_TICK);

    audio.ambience = LoadMusicStream(resolveAssetPath("assets/sfx/ambience.wav").c_str());
    audio.ambience.looping = true;
    SetMusicVolume(audio.ambience, VOL_AMBIENCE);
    PlayMusicStream(audio.ambience);
    return audio;
}

void unloadMazeAudio(MazeAudio& audio) {
    for (int i = 0; i < STEP_SOUND_COUNT; i++) {
        UnloadSound(audio.walkSteps[i]);
        UnloadSound(audio.runSteps[i]);
        UnloadSound(audio.monsterSteps[i]);
    }
    UnloadSound(audio.exhaustedSfx);
    UnloadSound(audio.wallBump);
    UnloadSound(audio.doorLocked);
    UnloadSound(audio.doorUnlock);
    UnloadSound(audio.chestOpen);
    UnloadSound(audio.exitEscape);
    UnloadSound(audio.lureActive);
    UnloadSound(audio.chaseSting);
    UnloadSound(audio.heartbeat);
    UnloadSound(audio.jumpscare);
    UnloadSound(audio.levelClear);
    UnloadSound(audio.timerTick);

    StopMusicStream(audio.ambience);
    UnloadMusicStream(audio.ambience);
}

void playFootstep(MazeAudio& audio, int& stepCounter, bool sprinting) {
    Sound* bank = sprinting ? audio.runSteps : audio.walkSteps;
    int idx = stepCounter % STEP_SOUND_COUNT;
    stepCounter++;

    float jitter = GetRandomValue(0, FOOTSTEP_PITCH_JITTER) * 0.01f;
    float pitch = FOOTSTEP_PITCH_MIN + jitter;
    SetSoundVolume(bank[idx], sprinting ? VOL_RUN_STEP : VOL_WALK_STEP);
    SetSoundPitch(bank[idx], pitch);
    PlaySound(bank[idx]);
}

void playMonsterStep(MazeAudio& audio, int& monsterStepCounter,
                     Vector2 monsterPos, Vector2 playerPos, float distTiles) {
    int idx = monsterStepCounter % STEP_SOUND_COUNT;
    monsterStepCounter++;

    float proximity = clampf(1.0f - distTiles / MONSTER_STEP_HEAR_TILES, 0.0f, 1.0f);
    float volume = MONSTER_VOL_MIN
                 + MONSTER_VOL_RANGE * powf(proximity, MONSTER_VOL_CURVE);
    float panRaw = (monsterPos.x - playerPos.x) / (TILE_SIZE * MONSTER_PAN_RANGE_TILES);
    float pan = clampf(panRaw, -MONSTER_PAN_MAX, MONSTER_PAN_MAX);
    float jitter = GetRandomValue(0, MONSTER_PITCH_JITTER) * 0.01f;

    Sound& stepSound = audio.monsterSteps[idx];
    SetSoundVolume(stepSound, volume);
    setSoundPanCompat(stepSound, pan);
    SetSoundPitch(stepSound, MONSTER_PITCH_MIN + jitter);
    PlaySound(stepSound);
}
