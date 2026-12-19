#include "rythm.hpp"
#include "../debug/debug_ui.hpp"
#include "../debug/rythm_debug.hpp"
#include "../ui_fonts.hpp"
#include "raylib.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace {

// Duration scales cleanly by level pair: L1-2=15s, L3-4=20s, L5-6=25s, L7-8=30s, L9-10=40s
constexpr float GetRhythmDurationForLevel(int level) {
    if (level <= 2) return 15.0f;
    if (level <= 4) return 20.0f;
    if (level <= 6) return 25.0f;
    if (level <= 8) return 30.0f;
    return 40.0f;
}
// Hit windows are expressed as multiples of the receptor keycap height (`keyH`)
// so the timing feels identical on every monitor and centers right on the keycaps.
constexpr float AMAZING_KEY_FACTOR = 0.42f;
constexpr float PERFECT_KEY_FACTOR = 0.85f;
constexpr float GREAT_KEY_FACTOR = 1.28f;
constexpr float HIT_KEY_FACTOR = 1.75f;
constexpr float PASS_RATIO = 0.50f;
constexpr float WIN_SCREEN_DURATION = 2.0f;
constexpr float SCARE_SCREEN_DURATION = 2.4f;
constexpr int MONSTER_SPRITE_COLUMNS = 8;
constexpr int MONSTER_SPRITE_ROWS = 3;
constexpr float MONSTER_ANIMATION_FPS = 12.0f;
constexpr float BLOOD_SPAWN_INTERVAL = 0.16f;
constexpr float MONSTER_STEP_DISTANCE = 0.14f;
constexpr float MONSTER_STEP_SPEED = 0.18f;
constexpr int MAX_THREAT_BLOOD_DROPS = 24;
constexpr int MAX_MONSTER_STEPS = 7;
constexpr int PRE_FAILURE_MONSTER_STEPS = MAX_MONSTER_STEPS - 1;
constexpr int LANE_COUNT = 4;

enum class ScreenState {
    TITLE,
    PLAYING,
    WIN,
    SCARE
};

struct Note {
    int lane = 0;
    float hitAt = 0.0f;
    float spawnAt = 0.0f;
    bool resolved = false;
};

struct BloodDrop {
    float x = 0.5f;
    float y = 0.0f;
    float targetY = 0.5f;
    float speed = 0.8f;
    float scale = 1.0f;
};

struct TextureSet {
    Texture2D title{};
    Texture2D gameplay{};
    Texture2D floor{};
    Texture2D bones{};
    Texture2D chains{};
    Texture2D blood{};
    Texture2D player{};
    Texture2D door{};
    Texture2D monster{};
    Texture2D monsterSheet{};
};

struct SoundSet {
    Music music{};
    Sound perfect{};
    Sound chains{};
    Sound death{};
};

struct TitleDecoration {
    float x = 0.0f;
    float y = 0.0f;
    float scale = 1.0f;
    float rotation = 0.0f;
    bool chain = false;
};

std::string ResolveAssetPath(const char* path) {
    if (FileExists(path)) return path;

    const std::string parentPath = std::string("../") + path;
    if (FileExists(parentPath.c_str())) return parentPath;

    const std::string grandparentPath = std::string("../../") + path;
    if (FileExists(grandparentPath.c_str())) return grandparentPath;

    return std::string();
}

Texture2D LoadTextureIfPresent(const char* path, int filter = TEXTURE_FILTER_POINT) {
    const std::string resolved = ResolveAssetPath(path);
    if (resolved.empty()) {
        TraceLog(LOG_WARNING, "Rhythm asset not found: %s", path);
        return Texture2D{};
    }

    Texture2D texture = LoadTexture(resolved.c_str());
    if (texture.id == 0) {
        TraceLog(LOG_WARNING, "Unable to load rhythm asset: %s", resolved.c_str());
        return Texture2D{};
    }
    if (texture.id > 0) SetTextureFilter(texture, filter);
    return texture;
}

Sound LoadSoundIfPresent(const char* path) {
    const std::string resolved = ResolveAssetPath(path);
    if (resolved.empty()) {
        TraceLog(LOG_WARNING, "Rhythm sound not found: %s", path);
        return Sound{};
    }
    return LoadSound(resolved.c_str());
}

Music LoadMusicIfPresent(const char* path) {
    const std::string resolved = ResolveAssetPath(path);
    if (resolved.empty()) {
        TraceLog(LOG_WARNING, "Rhythm music not found: %s", path);
        return Music{};
    }
    return LoadMusicStream(resolved.c_str());
}

void PlaySoundIfReady(Sound sound) {
    if (sound.frameCount > 0) PlaySound(sound);
}

void DrawTextureFit(Texture2D texture, Rectangle destination, Color tint) {
    if (texture.id == 0 || texture.width <= 0 || texture.height <= 0) return;
    const Rectangle source{0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)};
    DrawTexturePro(texture, source, destination, Vector2{0.0f, 0.0f}, 0.0f, tint);
}

void DrawFontText(Font font, const char* text, Vector2 position, float size, Color tint, float spacing = 1.0f) {
    DrawTextEx(font, text, position, size, spacing, tint);
}

void DrawCenteredText(Font font, const char* text, float centerX, float y, float size, Color tint, float spacing = 1.0f) {
    const Vector2 dimensions = MeasureTextEx(font, text, size, spacing);
    DrawFontText(font, text, Vector2{centerX - dimensions.x * 0.5f, y}, size, tint, spacing);
}

std::vector<Note> BuildChart(float levelDuration, float sectionBreak) {
    std::vector<Note> chart;
    int previousLane = -1;
    int beat = 0;

    for (float hitAt = 1.6f; hitAt < levelDuration - 0.8f; ++beat) {
        const float progress = hitAt / levelDuration;
        const float flightTime = 2.10f - 0.55f * progress;
        int lane = GetRandomValue(0, LANE_COUNT - 1);
        if (lane == previousLane) lane = (lane + 1 + GetRandomValue(0, 2)) % LANE_COUNT;

        chart.push_back(Note{lane, hitAt, hitAt - flightTime, false});
        previousLane = lane;

        if (hitAt >= sectionBreak + 1.0f && beat % 5 == 2) {
            int secondLane = (lane + 1 + GetRandomValue(0, 2)) % LANE_COUNT;
            chart.push_back(Note{secondLane, hitAt, hitAt - flightTime, false});
        }

        const float interval = 0.95f - 0.28f * progress;
        hitAt += interval + GetRandomValue(-5, 5) * 0.008f;
    }
    return chart;
}

int CountPending(const std::vector<Note>& chart) {
    int pending = 0;
    for (const Note& note : chart) {
        if (!note.resolved) ++pending;
    }
    return pending;
}

void UpdateThreatBlood(std::vector<BloodDrop>& drops, float& spawnTimer, int& targetType,
    float dt, bool spawnNew) {
    if (spawnNew) {
        spawnTimer += dt;
        while (spawnTimer >= BLOOD_SPAWN_INTERVAL) {
            spawnTimer -= BLOOD_SPAWN_INTERVAL;
            float x = GetRandomValue(25, 90) / 100.0f;
            float targetY = GetRandomValue(48, 96) / 100.0f;
            if (targetType == 1) {
                x = GetRandomValue(52, 64) / 100.0f;
                targetY = GetRandomValue(62, 92) / 100.0f;
            } else if (targetType == 2) {
                x = GetRandomValue(38, 62) / 100.0f;
                targetY = GetRandomValue(25, 72) / 100.0f;
            }
            targetType = (targetType + 1) % 3;
            if (static_cast<int>(drops.size()) >= MAX_THREAT_BLOOD_DROPS) drops.erase(drops.begin());
            drops.push_back(BloodDrop{
                x, -0.08f, targetY,
                GetRandomValue(80, 130) / 100.0f,
                GetRandomValue(55, 105) / 100.0f
            });
        }
    } else {
        spawnTimer = 0.0f;
    }

    for (BloodDrop& drop : drops) {
        drop.y = std::min(drop.targetY, drop.y + drop.speed * dt);
    }
}

void DrawThreatBlood(Texture2D blood, const std::vector<BloodDrop>& drops, int screenW, int screenH) {
    if (blood.id == 0) return;
    const Rectangle source{0.0f, 0.0f, static_cast<float>(blood.width), static_cast<float>(blood.height)};
    for (const BloodDrop& drop : drops) {
        const float size = screenW * 0.055f * drop.scale;
        const Rectangle destination{drop.x * screenW - size * 0.5f,
            drop.y * screenH - size * 0.5f, size, size};
        DrawTexturePro(blood, source, destination, Vector2{size * 0.5f, size * 0.5f},
            drop.x * 360.0f, Color{205, 45, 50, 230});
    }
}

void DrawMonsterThreat(Texture2D door, Texture2D monsterSheet, Texture2D fallbackMonster,
    Texture2D chains, int screenW, int screenH, float laneRight, float approach, float animationTime, bool walking) {
    const float panelX = std::min(laneRight + screenW * 0.006f, screenW * 0.99f);
    const float panelWidth = std::max(1.0f, screenW * 0.995f - panelX);
    const Rectangle doorPanel{panelX, screenH * 0.56f, panelWidth, screenH * 0.44f};
    if (door.id > 0) {
        const float cropWidth = std::min(static_cast<float>(door.width),
            door.height * doorPanel.width / doorPanel.height);
        const Rectangle source{(door.width - cropWidth) * 0.5f, 0.0f, cropWidth, static_cast<float>(door.height)};
        DrawTexturePro(door, source, doorPanel, Vector2{0.0f, 0.0f}, 0.0f, Color{125, 125, 125, 230});
    } else {
        DrawRectangleRec(doorPanel, Color{8, 5, 8, 255});
        DrawRectangleLinesEx(doorPanel, 2.0f, Color{65, 20, 24, 255});
    }

    const Rectangle window{doorPanel.x + doorPanel.width * 0.14f, doorPanel.y + doorPanel.height * 0.08f,
        doorPanel.width * 0.72f, doorPanel.height * 0.76f};
    DrawRectangleRec(window, Color{4, 4, 7, 215});
    approach = std::clamp(approach, 0.0f, 1.0f);

    if (monsterSheet.id > 0) {
        const int frameWidth = monsterSheet.width / MONSTER_SPRITE_COLUMNS;
        const int frameHeight = monsterSheet.height / MONSTER_SPRITE_ROWS;
        if (frameWidth > 0 && frameHeight > 0) {
            const int frame = walking
                ? static_cast<int>(animationTime * MONSTER_ANIMATION_FPS) % MONSTER_SPRITE_COLUMNS : 0;
            const float frameX = static_cast<float>(frame * frameWidth);
            const Rectangle headSource{frameX + frameWidth * 0.23f, 0.0f,
                frameWidth * 0.54f, frameHeight * 0.44f};
            const float headAlpha = std::clamp(1.0f - approach / 0.14f, 0.0f, 1.0f);
            if (headAlpha > 0.0f) {
                const float headW = window.width * 0.58f;
                const float headH = window.height * 0.28f;
                const Rectangle headDestination{window.x + (window.width - headW) * 0.5f,
                    window.y + window.height * 0.08f, headW, headH};
                DrawTexturePro(monsterSheet, headSource, headDestination, Vector2{0.0f, 0.0f}, 0.0f,
                    Color{88, 70, 78, static_cast<unsigned char>(headAlpha * 255.0f)});
            }

            const float bodyAlpha = std::clamp(approach / 0.14f, 0.0f, 1.0f);
            if (bodyAlpha > 0.0f) {
                const Rectangle bodySource{frameX, 0.0f, static_cast<float>(frameWidth), static_cast<float>(frameHeight)};
                const float startX = window.x + window.width * 0.5f;
                const float startY = window.y + window.height * 0.68f;
                const float centerX = startX;
                const float centerY = startY + (screenH * 0.90f - startY) * approach;
                const float size = std::min(doorPanel.width * 0.88f, screenH * (0.045f + approach * 0.28f));
                const Rectangle destination{centerX - size * 0.5f, centerY - size * 0.5f, size, size};
                DrawTexturePro(monsterSheet, bodySource, destination, Vector2{0.0f, 0.0f}, 0.0f,
                    Color{220, 205, 210, static_cast<unsigned char>(bodyAlpha * 255.0f)});
            }
        }
    } else if (fallbackMonster.id > 0) {
        const float size = std::min(doorPanel.width * 0.88f, screenH * (0.045f + approach * 0.28f));
        const float centerX = doorPanel.x + doorPanel.width * 0.5f;
        const float centerY = doorPanel.y + doorPanel.height * 0.65f
            + (screenH * 0.90f - doorPanel.y - doorPanel.height * 0.65f) * approach;
        DrawTextureFit(fallbackMonster, Rectangle{centerX - size * 0.5f, centerY - size * 0.5f, size, size}, WHITE);
    }

    if (chains.id > 0) {
        const Rectangle source{0.0f, 0.0f, static_cast<float>(chains.width), static_cast<float>(chains.height)};
        const unsigned char alpha = static_cast<unsigned char>((1.0f - approach) * 230.0f);
        for (int side = 0; side < 2; ++side) {
            const float x = doorPanel.x + doorPanel.width * (side == 0 ? 0.12f : 0.72f);
            DrawTexturePro(chains, source,
                Rectangle{x, doorPanel.y + doorPanel.height * 0.02f, doorPanel.width * 0.16f, doorPanel.height * 0.9f},
                Vector2{0.0f, 0.0f}, 0.0f, Color{205, 195, 195, alpha});
        }
    }
}

} // namespace

RhythmOutcome RunRhythmSection(int level, bool showTitleScreen) {
    TextureSet textures;
    textures.title = LoadTextureIfPresent("rythm/assests/title_bg.png", TEXTURE_FILTER_BILINEAR);
    if (textures.title.id == 0) {
        textures.title = LoadTextureIfPresent("assets/rythm/title_bg.png", TEXTURE_FILTER_BILINEAR);
    }
    textures.gameplay = LoadTextureIfPresent("rythm/assests/screenwindow.jpeg", TEXTURE_FILTER_BILINEAR);
    textures.floor = LoadTextureIfPresent("maze/assets/floor.png");
    textures.bones = LoadTextureIfPresent("maze/assets/bones.png");
    textures.chains = LoadTextureIfPresent("maze/assets/chains.png");
    textures.blood = LoadTextureIfPresent("maze/assets/blood_stain.png");
    textures.player = LoadTextureIfPresent("assets/player.png");
    textures.door = LoadTextureIfPresent("rythm/assests/creepydoorwithmonster.png", TEXTURE_FILTER_BILINEAR);
    textures.monster = LoadTextureIfPresent("monster/assets/jumpscare_1.png", TEXTURE_FILTER_BILINEAR);
    textures.monsterSheet = LoadTextureIfPresent("rythm/assests/monster_sheet.png");
    if (textures.monsterSheet.id == 0) {
        textures.monsterSheet = LoadTextureIfPresent("monster/assets/monster_sheet.png");
    }

    SoundSet audio;
    audio.music = LoadMusicIfPresent("rythm/assests/horror_bg.mp3");
    audio.music.looping = true;
    if (audio.music.stream.buffer != nullptr) SetMusicVolume(audio.music, 0.48f);
    audio.perfect = LoadSoundIfPresent("rythm/assests/notePerfect.mp3");
    if (audio.perfect.frameCount > 0) SetSoundVolume(audio.perfect, 0.45f);
    audio.chains = LoadSoundIfPresent("rythm/assests/tanweraman-chain-rattling-prison-370007.mp3");
    audio.death = LoadSoundIfPresent("rythm/assests/death_scare.mp3");

    Font horrorFont = GetFontDefault();
    bool customFontLoaded = false;
    const std::string fontPath = ResolveAssetPath("assets/rythm/horror_font.ttf");
    if (!fontPath.empty()) {
        horrorFont = LoadFontEx(fontPath.c_str(), 96, nullptr, 0);
        customFontLoaded = horrorFont.texture.id > 0;
        if (!customFontLoaded) horrorFont = GetFontDefault();
        else SetTextureFilter(horrorFont.texture, TEXTURE_FILTER_BILINEAR);
    }
    CleanFont debugPixelFont = LoadPixelBitmapFont();

    const std::array<Color, LANE_COUNT> laneColors = {
        Color{160, 32, 45, 255}, Color{104, 51, 135, 255},
        Color{32, 112, 91, 255}, Color{179, 105, 38, 255}
    };
    const std::array<std::array<int, 2>, LANE_COUNT> keyCodes = {{
        {{KEY_D, KEY_ONE}}, {{KEY_F, KEY_TWO}}, {{KEY_J, KEY_THREE}}, {{KEY_K, KEY_FOUR}}
    }};

    std::vector<TitleDecoration> titleDecorations;
    for (int i = 0; i < 22; ++i) {
        titleDecorations.push_back(TitleDecoration{
            GetRandomValue(4, 96) / 100.0f,
            GetRandomValue(5, 94) / 100.0f,
            GetRandomValue(45, 110) / 100.0f,
            static_cast<float>(GetRandomValue(-35, 35)),
            i % 3 == 0
        });
    }

    const float levelDuration = GetRhythmDurationForLevel(level);
    const float sectionBreak = levelDuration * 0.5f;
    RhythmDebugState dbg{};
    ScreenState state = ScreenState::TITLE;
    std::vector<Note> chart;
    std::vector<BloodDrop> bloodDrops;
    std::vector<BloodDrop> scareBloodDrops;
    int threatBloodTargetType = 0;
    float levelTimer = 0.0f;
    float scareTimer = 0.0f;
    float scareBloodSpawnTimer = 0.0f;
    float monsterApproach = 0.0f;
    float monsterAnimationTimer = 0.0f;
    float winTimer = 0.0f;
    float jumpTimer = 0.0f;
    float judgementTimer = 0.0f;
    float screenShake = 0.0f;
    int hits = 0;
    int misses = 0;
    int score = 0;
    int combo = 0;
    int bestCombo = 0;
    int monsterSteps = 0;
    int charLane = 1;
    std::array<float, LANE_COUNT> laneFlashTimers{};
    int totalNotes = 0;
    std::string judgement = "READY";
    bool closeAfterScare = false;
    bool closeAfterWin = false;
    bool aborted = false;

    auto startGame = [&]() {
        chart = BuildChart(levelDuration, sectionBreak);
        bloodDrops.clear();
        scareBloodDrops.clear();
        threatBloodTargetType = 0;
        levelTimer = 0.0f;
        scareTimer = 0.0f;
        scareBloodSpawnTimer = 0.0f;
        monsterApproach = 0.0f;
        monsterAnimationTimer = 0.0f;
        winTimer = 0.0f;
        jumpTimer = 0.0f;
        judgementTimer = 1.5f;
        screenShake = 0.0f;
        hits = 0;
        misses = 0;
        score = 0;
        combo = 0;
        bestCombo = 0;
        monsterSteps = 0;
        charLane = 1;
        laneFlashTimers.fill(0.0f);
        totalNotes = static_cast<int>(chart.size());
        judgement = "LISTEN...";
        if (audio.music.stream.buffer != nullptr) {
            StopMusicStream(audio.music);
            PlayMusicStream(audio.music);
        }
        state = ScreenState::PLAYING;
    };

    if (!showTitleScreen) {
        startGame();
    }

    auto registerMiss = [&]() {
        ++misses;
        combo = 0;
        const int allowedMisses = totalNotes - static_cast<int>(std::ceil(totalNotes * PASS_RATIO));
        const int scheduledSteps = allowedMisses > 0
            ? std::min(PRE_FAILURE_MONSTER_STEPS, misses * PRE_FAILURE_MONSTER_STEPS / allowedMisses)
            : 0;
        if (scheduledSteps > monsterSteps) {
            monsterSteps = scheduledSteps;
            if (audio.chains.frameCount > 0 && !IsSoundPlaying(audio.chains)) {
                PlaySoundIfReady(audio.chains);
            }
        }
        judgement = "MISSED";
        judgementTimer = 0.65f;
        screenShake = 0.25f;
    };

    auto failGame = [&]() {
        if (audio.music.stream.buffer != nullptr) StopMusicStream(audio.music);
        PlaySoundIfReady(audio.death);
        monsterSteps = MAX_MONSTER_STEPS;
        monsterApproach = 1.0f;
        if (audio.chains.frameCount > 0 && !IsSoundPlaying(audio.chains)) {
            PlaySoundIfReady(audio.chains);
        }
        scareBloodSpawnTimer = BLOOD_SPAWN_INTERVAL;
        state = ScreenState::SCARE;
        scareTimer = 0.0f;
    };

    while (!WindowShouldClose() && !closeAfterScare && !closeAfterWin && !aborted) {
        const float dt = std::min(GetFrameTime(), 0.05f);
        const int screenW = GetRenderWidth();
        const int screenH = GetRenderHeight();
        Vector2 mousePos = GetMousePosition();
        if (GetScreenWidth() > 0 && GetScreenHeight() > 0) {
            mousePos.x *= static_cast<float>(screenW) / static_cast<float>(GetScreenWidth());
            mousePos.y *= static_cast<float>(screenH) / static_cast<float>(GetScreenHeight());
        }

        const float leftPanelW = screenW * 0.18f;
        const float boardX = screenW * 0.20f;
        const float boardW = screenW * 0.57f;
        const float boardY = screenH * 0.06f;
        const float boardH = screenH * 0.88f;
        const float laneW = boardW / LANE_COUNT;

        // Keycap receptors sit near the bottom of the highway, and `hitY` runs
        // right through the vertical center of the letters so notes land ON the keys.
        const float keyH = std::max(44.0f, screenH * 0.088f);
        const float hitY = boardY + boardH - keyH * 0.80f;
        const float hitDistance = hitY - boardY;

        const float amazingRadiusPx = AMAZING_KEY_FACTOR * keyH;
        const float perfectRadiusPx = PERFECT_KEY_FACTOR * keyH;
        const float greatRadiusPx = GREAT_KEY_FACTOR * keyH;
        const float hitRadiusPixels = HIT_KEY_FACTOR * keyH;
        const int requiredHits = static_cast<int>(std::ceil(totalNotes * PASS_RATIO));
        bool monsterStepping = false;

        const bool ctrlHeld = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        if (IsDebugTogglePressed(true)) {
            dbg.enabled = !dbg.enabled;
            TraceLog(LOG_INFO, "RHYTHM DEBUG: %s", dbg.enabled ? "ON" : "OFF");
        }

        if (state == ScreenState::TITLE) {
            const Rectangle startButton{
                screenW * 0.32f, screenH * 0.72f, screenW * 0.36f, screenH * 0.105f
            };
            const bool startClicked = CheckCollisionPointRec(mousePos, startButton)
                && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
            const int pressedKey = GetKeyPressed();
            const bool isModifierOrDebug = ctrlHeld || pressedKey == KEY_F1
                || pressedKey == KEY_LEFT_CONTROL || pressedKey == KEY_RIGHT_CONTROL
                || pressedKey == KEY_LEFT_SUPER || pressedKey == KEY_RIGHT_SUPER
                || pressedKey == KEY_LEFT_SHIFT || pressedKey == KEY_RIGHT_SHIFT
                || pressedKey == KEY_LEFT_ALT || pressedKey == KEY_RIGHT_ALT;
            const bool anyKeyPressed = (pressedKey != KEY_NULL && !isModifierOrDebug);
            if (IsKeyPressed(KEY_ESCAPE)) {
                aborted = true;
            } else if (startClicked || anyKeyPressed) {
                startGame();
            }
        } else if (state == ScreenState::PLAYING) {
            levelTimer += dt;
            if (audio.music.stream.buffer != nullptr) UpdateMusicStream(audio.music);
            jumpTimer = std::max(0.0f, jumpTimer - dt);
            judgementTimer = std::max(0.0f, judgementTimer - dt);
            screenShake = std::max(0.0f, screenShake - dt);
            for (float& flashTimer : laneFlashTimers) {
                flashTimer = std::max(0.0f, flashTimer - dt);
            }

            for (BloodDrop& drop : bloodDrops) {
                drop.y = std::min(drop.targetY, drop.y + drop.speed * dt);
            }

            for (int lane = 0; lane < LANE_COUNT; ++lane) {
                // Don't fire lane 0 (KEY_D) when the user is pressing Ctrl+D / Cmd+D for debug
                if (ctrlHeld) continue;
                if (!IsKeyPressed(keyCodes[lane][0]) && !IsKeyPressed(keyCodes[lane][1])) continue;
                charLane = lane;
                laneFlashTimers[lane] = 0.22f;
                int bestMatch = -1;
                float bestDistancePixels = hitRadiusPixels + 1.0f;
                int nearestOtherLane = -1;
                float otherDistancePixels = hitRadiusPixels + 1.0f;

                for (int i = 0; i < static_cast<int>(chart.size()); ++i) {
                    const Note& note = chart[i];
                    if (note.resolved) continue;
                    const float flightTime = 2.10f - 0.55f * (note.hitAt / levelDuration);
                    const float noteY = hitY - (note.hitAt - levelTimer) * hitDistance / flightTime;
                    const float distancePixels = std::fabs(noteY - hitY);
                    if (distancePixels > hitRadiusPixels) continue;
                    if (note.lane == lane && distancePixels < bestDistancePixels) {
                        bestMatch = i;
                        bestDistancePixels = distancePixels;
                    } else if (note.lane != lane && distancePixels < otherDistancePixels) {
                        nearestOtherLane = i;
                        otherDistancePixels = distancePixels;
                    }
                }

                jumpTimer = 0.34f;
                if (bestMatch >= 0) {
                    Note& note = chart[bestMatch];
                    note.resolved = true;
                    ++hits;
                    ++combo;
                    bestCombo = std::max(bestCombo, combo);
                    const int points = bestDistancePixels <= amazingRadiusPx ? 5
                        : (bestDistancePixels <= perfectRadiusPx ? 3
                            : (bestDistancePixels <= greatRadiusPx ? 2 : 1));
                    score += points;
                    if (points == 5) judgement = "AMAZING  +5";
                    else if (points == 3) judgement = "PERFECT  +3";
                    else if (points == 2) judgement = "GREAT  +2";
                    else judgement = "GOOD  +1";
                    judgementTimer = 0.55f;
                    if (points == 3) {
                        PlaySoundIfReady(audio.perfect);
                    }
                    bloodDrops.push_back(BloodDrop{
                        GetRandomValue(18, 82) / 100.0f, 0.0f,
                        GetRandomValue(25, 78) / 100.0f,
                        GetRandomValue(55, 100) / 100.0f,
                        GetRandomValue(65, 110) / 100.0f
                    });
                } else if (nearestOtherLane >= 0) {
                    // Don't destroy a note in another lane on an accidental tap;
                    // just mark the press off-beat so players can still recover it!
                    judgement = "OFF BEAT";
                    judgementTimer = 0.40f;
                } else {
                    judgement = "OFF BEAT";
                    judgementTimer = 0.45f;
                }
            }

            for (Note& note : chart) {
                const float flightTime = 2.10f - 0.55f * (note.hitAt / levelDuration);
                const float lateWindow = hitRadiusPixels * flightTime / hitDistance;
                if (!note.resolved && levelTimer > note.hitAt + lateWindow) {
                    note.resolved = true;
                    registerMiss();
                }
            }

            const float monsterTarget = std::min(1.0f, monsterSteps * MONSTER_STEP_DISTANCE);
            monsterStepping = monsterApproach + 0.001f < monsterTarget;
            if (monsterStepping) {
                monsterApproach = std::min(monsterTarget, monsterApproach + dt * MONSTER_STEP_SPEED);
                monsterAnimationTimer += dt;
                if (audio.chains.frameCount > 0 && !IsSoundPlaying(audio.chains)) {
                    PlaySoundIfReady(audio.chains);
                }
            }
            monsterStepping = monsterApproach + 0.001f < monsterTarget;
            UpdateThreatBlood(scareBloodDrops, scareBloodSpawnTimer, threatBloodTargetType, dt, monsterStepping);

            if (dbg.autoHit) {
                for (Note& note : chart) {
                    if (!note.resolved && levelTimer >= note.hitAt - 0.04f && levelTimer <= note.hitAt + 0.08f) {
                        note.resolved = true;
                        charLane = note.lane;
                        laneFlashTimers[note.lane] = 0.16f;
                        ++hits;
                        ++combo;
                        bestCombo = std::max(bestCombo, combo);
                        score += 3;
                        judgement = "AUTO PERFECT";
                        judgementTimer = 0.35f;
                    }
                }
            }

            const int pending = CountPending(chart);
            if (hits + pending < requiredHits) {
                failGame();
            } else if (levelTimer >= levelDuration && pending == 0) {
                if (audio.music.stream.buffer != nullptr) StopMusicStream(audio.music);
                state = ScreenState::WIN;
                winTimer = 0.0f;
            }
        } else if (state == ScreenState::SCARE) {
            scareTimer += dt;
            if (scareTimer >= SCARE_SCREEN_DURATION) closeAfterScare = true;
        } else if (state == ScreenState::WIN) {
            winTimer += dt;
            if (winTimer >= WIN_SCREEN_DURATION) closeAfterWin = true;
        }

        BeginDrawing();
        ClearBackground(Color{5, 5, 7, 255});

        if (state == ScreenState::TITLE) {
            DrawTextureFit(textures.title, Rectangle{0.0f, 0.0f, static_cast<float>(screenW), static_cast<float>(screenH)}, WHITE);
            DrawRectangle(0, 0, screenW, screenH, Color{5, 2, 4, 75});

            for (const TitleDecoration& decoration : titleDecorations) {
                const float x = decoration.x * screenW;
                const float y = decoration.y * screenH;
                if (decoration.chain && textures.chains.id > 0) {
                    const Rectangle source{0.0f, 0.0f, static_cast<float>(textures.chains.width), static_cast<float>(textures.chains.height)};
                    const Rectangle destination{x, y, screenW * 0.035f, screenH * 0.13f * decoration.scale};
                    DrawTexturePro(textures.chains, source, destination, Vector2{destination.width * 0.5f, 0.0f},
                        decoration.rotation * 0.25f, Color{190, 185, 185, 180});
                } else if (textures.bones.id > 0) {
                    const float size = screenH * 0.065f * decoration.scale;
                    const Rectangle source{0.0f, 0.0f, static_cast<float>(textures.bones.width), static_cast<float>(textures.bones.height)};
                    const Rectangle destination{x, y, size, size * 0.68f};
                    DrawTexturePro(textures.bones, source, destination, Vector2{size * 0.5f, size * 0.34f},
                        decoration.rotation, Color{210, 205, 190, 175});
                }
            }

            DrawRectangle(0, static_cast<int>(screenH * 0.19f), screenW, static_cast<int>(screenH * 0.32f), Color{8, 3, 5, 190});
            DrawRectangleLinesEx(Rectangle{screenW * 0.06f, screenH * 0.19f, screenW * 0.88f, screenH * 0.32f},
                2.0f, Color{145, 22, 27, 225});
            DrawCenteredText(horrorFont, "DANCE INTO THE HELL", screenW * 0.5f, screenH * 0.255f,
                screenW * 0.052f, Color{242, 226, 218, 255}, 2.5f);
            DrawCenteredText(horrorFont, TextFormat("LEVEL %d RITUAL. %.0f SECONDS. ONE CHANCE.", level, levelDuration), screenW * 0.5f,
                screenH * 0.405f, screenW * 0.018f, Color{213, 160, 157, 255}, 1.2f);

            const Rectangle startButton{
                screenW * 0.32f, screenH * 0.72f, screenW * 0.36f, screenH * 0.105f
            };
            const bool hovered = CheckCollisionPointRec(mousePos, startButton);
            DrawRectangleRec(startButton, hovered ? Color{142, 17, 25, 245} : Color{53, 7, 11, 235});
            DrawRectangleLinesEx(startButton, 3.0f, hovered ? Color{255, 104, 104, 255} : Color{174, 33, 39, 255});
            DrawCenteredText(horrorFont, "BEGIN THE RITUAL", screenW * 0.5f,
                startButton.y + startButton.height * 0.30f, screenW * 0.026f, WHITE, 1.8f);
            DrawCenteredText(horrorFont, "PRESS ANY KEY TO BEGIN", screenW * 0.5f,
                screenH * 0.665f, screenW * 0.019f, Color{220, 92, 92, 255}, 1.5f);
            DrawCenteredText(GetFontDefault(), "D/1  F/2  J/3  K/4: STRIKE THE SKULLS - HIT 50% TO SURVIVE  [Ctrl+Q: DEBUG]",
                screenW * 0.5f, screenH * 0.865f, screenH * 0.022f, Color{200, 190, 190, 255});

            if (dbg.enabled) {
                RhythmDebugStats titleStats{};
                titleStats.level = level;
                titleStats.duration = levelDuration;
                titleStats.hitRadiusPx = hitRadiusPixels;
                titleStats.twoPtRadiusPx = greatRadiusPx;
                titleStats.perfectRadiusPx = perfectRadiusPx;
                titleStats.amazingRadiusPx = amazingRadiusPx;
                RhythmDebugActions titleAct = DrawRhythmDebugPanel(dbg, titleStats, debugPixelFont.font, screenW, screenH, mousePos);
                if (titleAct.instantWin) {
                    closeAfterWin = true;
                } else if (titleAct.instantFail) {
                    closeAfterScare = true;
                }
            }
        } else if (state == ScreenState::PLAYING) {
            // Subtle dimmed backdrop behind the crisp tutorial-style highway
            if (textures.gameplay.id > 0) {
                const Rectangle source{3.0f, 30.0f, static_cast<float>(textures.gameplay.width - 6),
                    static_cast<float>(textures.gameplay.height - 34)};
                DrawTexturePro(textures.gameplay, source,
                    Rectangle{0.0f, 0.0f, static_cast<float>(screenW), static_cast<float>(screenH)},
                    Vector2{0.0f, 0.0f}, 0.0f, Color{95, 85, 90, 255});
                DrawRectangle(0, 0, screenW, screenH, Color{4, 3, 6, 175});
            } else {
                DrawRectangle(0, 0, screenW, screenH, Color{4, 4, 6, 255});
            }
            DrawRectangle(0, 0, static_cast<int>(leftPanelW), screenH, Color{9, 8, 12, 245});
            DrawRectangleLines(static_cast<int>(leftPanelW - 2), 0, 2, screenH, Color{125, 36, 40, 235});

            const float panelTextX = screenW * 0.022f;
            const float hudSize = screenH * 0.025f;
            DrawFontText(debugPixelFont.font, TextFormat("LEVEL %d", level), Vector2{panelTextX, screenH * 0.07f}, hudSize * 1.15f, Color{236, 212, 188, 255});
            const bool secondSection = levelTimer >= sectionBreak;
            DrawFontText(debugPixelFont.font, secondSection ? "RITUAL II" : "RITUAL I",
                Vector2{panelTextX, screenH * 0.13f}, hudSize * 1.0f, Color{215, 72, 76, 255});
            DrawFontText(debugPixelFont.font, secondSection ? "CHOIR AWAKENS" : "FIRST VERSE",
                Vector2{panelTextX, screenH * 0.185f}, hudSize * 0.62f, Color{178, 162, 160, 255});

            const float timeLeft = std::max(0.0f, levelDuration - levelTimer);
            DrawFontText(debugPixelFont.font, TextFormat("%02d:%02d", static_cast<int>(timeLeft) / 60,
                static_cast<int>(timeLeft) % 60), Vector2{panelTextX, screenH * 0.29f}, hudSize * 1.45f, WHITE);
            DrawFontText(debugPixelFont.font, TextFormat("HITS  %d / %d", hits, totalNotes),
                Vector2{panelTextX, screenH * 0.39f}, hudSize * 0.72f, Color{130, 230, 165, 255});
            DrawFontText(debugPixelFont.font, TextFormat("MISSES  %d", misses),
                Vector2{panelTextX, screenH * 0.445f}, hudSize * 0.72f, Color{235, 108, 108, 255});
            DrawFontText(debugPixelFont.font, TextFormat("GOAL  %d / %d", requiredHits, totalNotes),
                Vector2{panelTextX, screenH * 0.50f}, hudSize * 0.68f, Color{212, 196, 168, 255});
            DrawFontText(debugPixelFont.font, TextFormat("SCORE  %d", score),
                Vector2{panelTextX, screenH * 0.59f}, hudSize * 0.76f, Color{238, 206, 138, 255});
            DrawFontText(debugPixelFont.font, TextFormat("COMBO  %d", combo),
                Vector2{panelTextX, screenH * 0.65f}, hudSize * 0.70f, Color{205, 188, 188, 255});
            DrawFontText(debugPixelFont.font, "D/1 F/2 J/3 K/4",
                Vector2{panelTextX, screenH * 0.77f}, hudSize * 0.60f, Color{220, 208, 196, 255});
            DrawFontText(debugPixelFont.font, "HIT ON THE KEYS",
                Vector2{panelTextX, screenH * 0.825f}, hudSize * 0.54f, Color{232, 188, 120, 255});
            DrawFontText(debugPixelFont.font, "50% TO UNLOCK",
                Vector2{panelTextX, screenH * 0.875f}, hudSize * 0.58f, Color{210, 88, 88, 255});

            // Crisp dark highway frame matching the tutorial card
            DrawRectangle(static_cast<int>(boardX - 3), static_cast<int>(boardY - 3),
                static_cast<int>(boardW + 6), static_cast<int>(boardH + 6), Color{165, 135, 110, 215});
            DrawRectangle(static_cast<int>(boardX), static_cast<int>(boardY),
                static_cast<int>(boardW), static_cast<int>(boardH), Color{8, 8, 12, 248});

            const std::array<const char*, LANE_COUNT> receptorLabels = {"D / 1", "F / 2", "J / 3", "K / 4"};
            for (int lane = 0; lane < LANE_COUNT; ++lane) {
                const float x = boardX + lane * laneW;
                const Rectangle laneRect{x, boardY, laneW, boardH};
                Color shade = laneColors[lane];
                const float flash = std::clamp(laneFlashTimers[lane] / 0.22f, 0.0f, 1.0f);
                shade.a = static_cast<unsigned char>(55.0f + flash * 125.0f);
                DrawRectangleRec(laneRect, shade);
                DrawLineEx({x, boardY}, {x, boardY + boardH}, 1.5f, Color{55, 52, 62, 210});
            }
            DrawLineEx({boardX + boardW, boardY}, {boardX + boardW, boardY + boardH}, 1.5f, Color{55, 52, 62, 210});

            // Subtle target band + bright hit line centered straight through the keycap row
            DrawRectangleRec(Rectangle{boardX, hitY - keyH * 0.5f, boardW, keyH}, Color{245, 225, 175, 26});
            DrawLineEx({boardX, hitY}, {boardX + boardW, hitY}, 3.0f, Color{245, 225, 175, 240});

            // Draw pixel-boxed receptor keys directly on `hitY` (notes land right on top of them!)
            for (int lane = 0; lane < LANE_COUNT; ++lane) {
                const float x = boardX + lane * laneW;
                const Rectangle keyRec{x + 8.0f, hitY - keyH * 0.5f, laneW - 16.0f, keyH};
                bool noteInZone = false;
                for (const Note& note : chart) {
                    if (note.resolved || note.lane != lane) continue;
                    const float flightTime = 2.10f - 0.55f * (note.hitAt / levelDuration);
                    const float ny = hitY - (note.hitAt - levelTimer) * hitDistance / flightTime;
                    if (std::fabs(ny - hitY) <= perfectRadiusPx) {
                        noteInZone = true;
                        break;
                    }
                }
                const bool pressedLit = (laneFlashTimers[lane] > 0.0f);
                const bool lit = pressedLit || noteInZone;

                Color keyBg = pressedLit ? Color{240, 232, 210, 245}
                            : (noteInZone ? Color{78, 66, 48, 230} : Color{22, 20, 28, 232});
                Color keyBorder = lit ? Color{250, 224, 156, 255} : Color{118, 108, 120, 220};
                Color keyFg = pressedLit ? Color{14, 10, 12, 255} : Color{236, 228, 216, 255};

                DrawRectangleRec(keyRec, keyBg);
                DrawRectangleLinesEx(keyRec, 2.5f, keyBorder);
                DrawCenteredText(debugPixelFont.font, receptorLabels[lane],
                    keyRec.x + keyRec.width * 0.5f, keyRec.y + keyRec.height * 0.5f - screenH * 0.015f,
                    screenH * 0.026f, keyFg);
            }

            const float progress = std::min(1.0f, levelTimer / levelDuration);
            for (const Note& note : chart) {
                if (note.resolved || levelTimer < note.spawnAt) continue;
                const float flightTime = 2.10f - 0.55f * (note.hitAt / levelDuration);
                const float noteY = hitY - (note.hitAt - levelTimer) * hitDistance / flightTime;
                const float centerX = boardX + note.lane * laneW + laneW * 0.5f;
                const float size = laneW * (0.38f + 0.06f * progress);
                if (textures.bones.id > 0) {
                    const Rectangle source{0.0f, 0.0f, static_cast<float>(textures.bones.width), static_cast<float>(textures.bones.height)};
                    const Rectangle destination{centerX - size * 0.5f, noteY - size * 0.34f, size, size * 0.68f};
                    const float pulse = 1.0f + 0.07f * std::sin(GetTime() * 8.0);
                    DrawTexturePro(textures.bones, source, Rectangle{destination.x, destination.y,
                        destination.width * pulse, destination.height * pulse}, Vector2{destination.width * 0.5f, destination.height * 0.5f},
                        0.0f, WHITE);
                } else {
                    DrawCircleV(Vector2{centerX, noteY}, size * 0.35f, Color{223, 204, 174, 255});
                }
            }

            // Notes drawn AFTER keycap boxes so skulls visibly land ON the keys!
            const float characterX = boardX + charLane * laneW + laneW * 0.5f;
            const float characterBaseY = hitY - keyH * 0.65f;
            const float characterW = laneW * 0.55f;
            if (textures.player.id > 0) {
                const float characterH = characterW * textures.player.height / textures.player.width;
                const float jumpProgress = std::clamp(1.0f - jumpTimer / 0.34f, 0.0f, 1.0f);
                const float jumpOffset = std::sin(jumpProgress * 3.14159265f) * screenH * 0.045f;
                DrawTextureFit(textures.player, Rectangle{characterX - characterW * 0.5f,
                    characterBaseY - characterH - jumpOffset, characterW, characterH}, Color{255, 255, 255, 190});
            }

            if (judgementTimer > 0.0f) {
                const Color judgementColor = judgement.find("PERFECT") != std::string::npos
                    || judgement.find("AMAZING") != std::string::npos
                    ? Color{255, 223, 163, 255}
                    : (judgement.find("MISSED") != std::string::npos ? Color{238, 80, 80, 255} : WHITE);
                DrawCenteredText(debugPixelFont.font, judgement.c_str(), boardX + boardW * 0.5f,
                    boardY + boardH * 0.04f, screenH * 0.036f, judgementColor);
            }
            if (textures.blood.id > 0) {
                const Rectangle source{0.0f, 0.0f, static_cast<float>(textures.blood.width), static_cast<float>(textures.blood.height)};
                for (const BloodDrop& drop : bloodDrops) {
                    const float x = boardX + drop.x * boardW;
                    const float y = boardY + drop.y * boardH;
                    const float size = laneW * 0.20f * drop.scale;
                    DrawTexturePro(textures.blood, source, Rectangle{x - size * 0.5f, y - size * 0.34f, size, size * 0.68f},
                        Vector2{size * 0.5f, size * 0.34f}, 0.0f, Color{225, 210, 210, 220});
                }
            }
            DrawMonsterThreat(textures.door, textures.monsterSheet, textures.monster, textures.chains,
                screenW, screenH, boardX + boardW, monsterApproach, monsterAnimationTimer, monsterStepping);
            DrawThreatBlood(textures.blood, scareBloodDrops, screenW, screenH);
            if (screenShake > 0.0f) {
                DrawRectangle(0, 0, screenW, screenH, Color{160, 0, 0, static_cast<unsigned char>(screenShake * 180.0f)});
            }

            // Debug radii overlay & Ctrl+D sidebar
            RhythmDebugStats dbgStats{};
            dbgStats.level = level;
            dbgStats.timeElapsed = levelTimer;
            dbgStats.duration = levelDuration;
            dbgStats.hits = hits;
            dbgStats.requiredHits = requiredHits;
            dbgStats.totalNotes = totalNotes;
            dbgStats.misses = misses;
            dbgStats.combo = combo;
            dbgStats.monsterSteps = monsterSteps;
            dbgStats.hitRadiusPx = hitRadiusPixels;
            dbgStats.twoPtRadiusPx = greatRadiusPx;
            dbgStats.perfectRadiusPx = perfectRadiusPx;
            dbgStats.amazingRadiusPx = amazingRadiusPx;

            if (dbg.enabled && dbg.showRadii) {
                DrawRhythmDebugRadii(boardX, boardW, hitY, dbgStats);
            }
            RhythmDebugActions dbgAct = DrawRhythmDebugPanel(dbg, dbgStats, debugPixelFont.font, screenW, screenH, mousePos);
            if (dbgAct.instantWin) {
                if (audio.music.stream.buffer != nullptr) StopMusicStream(audio.music);
                hits = totalNotes;
                state = ScreenState::WIN;
                winTimer = 0.0f;
            } else if (dbgAct.instantFail) {
                failGame();
            } else if (dbgAct.skipTenSec) {
                levelTimer = std::min(levelDuration, levelTimer + 10.0f);
                for (Note& note : chart) {
                    if (!note.resolved && note.hitAt < levelTimer - 0.08f) {
                        note.resolved = true;
                        ++hits;
                    }
                }
            }
        } else if (state == ScreenState::SCARE) {
            DrawRectangle(0, 0, screenW, screenH, Color{35, 0, 4, 255});
            if (textures.monster.id > 0) {
                const float scale = 1.0f + std::min(scareTimer, 1.0f) * 0.22f;
                const float drawW = screenW * 0.86f * scale;
                const float drawH = screenH * 0.92f * scale;
                DrawTextureFit(textures.monster, Rectangle{(screenW - drawW) * 0.5f,
                    (screenH - drawH) * 0.5f, drawW, drawH}, WHITE);
            }
            DrawRectangle(0, 0, screenW, screenH, Color{120, 0, 7, static_cast<unsigned char>(35 + 65 * std::fabs(std::sin(scareTimer * 24.0f)))});
            DrawCenteredText(horrorFont, "THE RITUAL CLAIMS YOU", screenW * 0.5f,
                screenH * 0.84f, screenW * 0.045f, Color{255, 226, 218, 255});
        } else if (state == ScreenState::WIN) {
            DrawRectangle(0, 0, screenW, screenH, Color{8, 5, 7, 255});
            if (textures.title.id > 0) {
                DrawTextureFit(textures.title, Rectangle{0.0f, 0.0f, static_cast<float>(screenW), static_cast<float>(screenH)},
                    Color{90, 90, 90, 255});
                DrawRectangle(0, 0, screenW, screenH, Color{4, 3, 4, 185});
            }
            DrawCenteredText(horrorFont, "YOU SURVIVED THE RITUAL", screenW * 0.5f,
                screenH * 0.38f, screenW * 0.05f, Color{231, 211, 183, 255});
            DrawCenteredText(GetFontDefault(), TextFormat("%d / %d bones struck   |   SCORE %d", hits, totalNotes, score),
                screenW * 0.5f, screenH * 0.50f, screenH * 0.033f, WHITE);
            DrawCenteredText(GetFontDefault(), "RETURNING...", screenW * 0.5f,
                screenH * 0.61f, screenH * 0.024f, Color{206, 186, 186, 255});
        }

        EndDrawing();
    }

    if (audio.music.stream.buffer != nullptr) StopMusicStream(audio.music);
    if (textures.title.id > 0) UnloadTexture(textures.title);
    if (textures.gameplay.id > 0) UnloadTexture(textures.gameplay);
    if (textures.floor.id > 0) UnloadTexture(textures.floor);
    if (textures.bones.id > 0) UnloadTexture(textures.bones);
    if (textures.chains.id > 0) UnloadTexture(textures.chains);
    if (textures.blood.id > 0) UnloadTexture(textures.blood);
    if (textures.player.id > 0) UnloadTexture(textures.player);
    if (textures.door.id > 0) UnloadTexture(textures.door);
    if (textures.monster.id > 0) UnloadTexture(textures.monster);
    if (textures.monsterSheet.id > 0) UnloadTexture(textures.monsterSheet);
    if (customFontLoaded) UnloadFont(horrorFont);
    debugPixelFont.unload();
    if (audio.music.stream.buffer != nullptr) UnloadMusicStream(audio.music);
    if (audio.perfect.frameCount > 0) UnloadSound(audio.perfect);
    if (audio.chains.frameCount > 0) UnloadSound(audio.chains);
    if (audio.death.frameCount > 0) UnloadSound(audio.death);

    if (WindowShouldClose()) return RhythmOutcome::WINDOW_CLOSED;
    if (aborted) return RhythmOutcome::ABORTED_TO_MENU;
    return closeAfterWin ? RhythmOutcome::WIN : RhythmOutcome::FAIL;
}
