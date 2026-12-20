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

constexpr float GetRhythmDurationForLevel(int level) {
    if (level <= 1) return 15.0f;
    if (level == 2) return 30.0f;
    if (level == 3) return 45.0f;
    return 60.0f;
}

int GetRhythmDifficultyLevel(int level) {
    return std::clamp(level, 1, 4);
}

float GetNoteFlightTime(int level, float progress) {
    const float difficulty = static_cast<float>(GetRhythmDifficultyLevel(level) - 1);
    const float speedUp = std::clamp(progress, 0.0f, 1.0f);
    return std::max(0.85f,
        2.10f - difficulty * 0.13f - speedUp * (0.55f + difficulty * 0.05f));
}

float GetNoteInterval(int level, float progress) {
    const float difficulty = static_cast<float>(GetRhythmDifficultyLevel(level) - 1);
    const float speedUp = std::clamp(progress, 0.0f, 1.0f);
    return std::max(0.45f,
        0.95f - difficulty * 0.07f - speedUp * (0.28f + difficulty * 0.04f));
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
    float holdDuration = 0.0f; // > 0 = hold note (press & keep holding through the tail)
    bool holding = false;      // head was caught and player is currently holding the key
};

struct BloodDrop {
    float x = 0.5f;
    float y = 0.0f;
    float targetY = 0.5f;
    float speed = 0.8f;
    float scale = 1.0f;
};

struct TextureSet {
    Texture2D wall{};
    Texture2D floor{};
    Texture2D bones{};
    Texture2D chains{};
    Texture2D blood{};
    Texture2D player{};
    Texture2D piano{};
    Texture2D monster{};
    Texture2D monsterSheet{};
};

struct SoundSet {
    Music music{};
    Sound chains{};
    Sound death{};
};

struct TitleDecoration {
    float x = 0.0f;
    float y = 0.0f;
    float scale = 1.0f;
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

Rectangle PixelAligned(Rectangle rectangle) {
    rectangle.x = roundf(rectangle.x);
    rectangle.y = roundf(rectangle.y);
    rectangle.width = roundf(rectangle.width);
    rectangle.height = roundf(rectangle.height);
    return rectangle;
}

void DrawTextureFit(Texture2D texture, Rectangle destination, Color tint) {
    if (texture.id == 0 || texture.width <= 0 || texture.height <= 0) return;
    const Rectangle source{0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)};
    DrawTexturePro(texture, source, PixelAligned(destination), Vector2{0.0f, 0.0f}, 0.0f, tint);
}

void DrawTiledTexture(Texture2D texture, Rectangle area, float tileSize, Color tint = WHITE) {
    if (texture.id == 0 || texture.width <= 0 || texture.height <= 0 || tileSize <= 0.0f) return;
    area = PixelAligned(area);
    const float right = area.x + area.width;
    const float bottom = area.y + area.height;
    for (float y = area.y; y < bottom; y += tileSize) {
        const float drawHeight = std::min(tileSize, bottom - y);
        for (float x = area.x; x < right; x += tileSize) {
            const float drawWidth = std::min(tileSize, right - x);
            const Rectangle source{
                0.0f, 0.0f,
                texture.width * drawWidth / tileSize,
                texture.height * drawHeight / tileSize
            };
            const Rectangle destination{x, y, drawWidth, drawHeight};
            DrawTexturePro(texture, source, destination, Vector2{0.0f, 0.0f}, 0.0f, tint);
        }
    }
}

float GetDungeonTileSize(int screenW, int screenH) {
    const float scale = std::min(screenW / 1280.0f, screenH / 720.0f);
    const float pixelScale = std::max(1.0f, floorf(scale + 0.5f));
    return 64.0f * pixelScale;
}

void DrawDungeonBackdrop(const TextureSet& textures, int screenW, int screenH, Color shade) {
    const float tileSize = GetDungeonTileSize(screenW, screenH);
    const float floorTop = floorf(screenH * 0.72f / tileSize) * tileSize;
    DrawRectangle(0, 0, screenW, screenH, Color{5, 5, 7, 255});
    DrawTiledTexture(textures.wall, Rectangle{0.0f, 0.0f, (float)screenW, floorTop}, tileSize);
    DrawTiledTexture(textures.floor, Rectangle{0.0f, floorTop, (float)screenW, screenH - floorTop}, tileSize);
    DrawRectangle(0, 0, screenW, screenH, shade);
}

void DrawPixelFrame(Rectangle rectangle, int borderSize, Color fill, Color border) {
    rectangle = PixelAligned(rectangle);
    const int x = static_cast<int>(rectangle.x);
    const int y = static_cast<int>(rectangle.y);
    const int width = static_cast<int>(rectangle.width);
    const int height = static_cast<int>(rectangle.height);
    const int thickness = std::max(1, borderSize);
    DrawRectangle(x, y, width, height, fill);
    DrawRectangle(x, y, width, thickness, border);
    DrawRectangle(x, y + height - thickness, width, thickness, border);
    DrawRectangle(x, y, thickness, height, border);
    DrawRectangle(x + width - thickness, y, thickness, height, border);
}

void DrawPixelBulb(float centerX, float centerY, int unit, float brightness) {
    brightness = std::clamp(brightness, 0.0f, 1.0f);
    const int cx = static_cast<int>(roundf(centerX));
    const int cy = static_cast<int>(roundf(centerY));
    const Color bulb{
        static_cast<unsigned char>(78 + 177 * brightness),
        static_cast<unsigned char>(70 + 145 * brightness),
        static_cast<unsigned char>(67 + 45 * brightness),
        255
    };
    const Color base = brightness > 0.25f ? Color{122, 91, 56, 255} : Color{53, 48, 47, 255};

    if (brightness > 0.05f) {
        DrawRectangle(cx - unit * 4, cy - unit * 4, unit * 8, unit * 8,
            Color{220, 164, 71, static_cast<unsigned char>(brightness * 55.0f)});
    }

    DrawRectangle(cx - unit * 2, cy - unit * 3, unit * 4, unit, bulb);
    DrawRectangle(cx - unit * 3, cy - unit * 2, unit * 6, unit * 3, bulb);
    DrawRectangle(cx - unit * 2, cy + unit, unit * 4, unit, bulb);
    DrawRectangle(cx - unit, cy + unit * 2, unit * 2, unit, base);
    DrawRectangle(cx - unit * 2, cy + unit * 3, unit * 4, unit, base);
}

void DrawPixelBorder(Rectangle rectangle, int borderSize, Color border) {
    rectangle = PixelAligned(rectangle);
    const int x = static_cast<int>(rectangle.x);
    const int y = static_cast<int>(rectangle.y);
    const int width = static_cast<int>(rectangle.width);
    const int height = static_cast<int>(rectangle.height);
    const int thickness = std::max(1, borderSize);
    DrawRectangle(x, y, width, thickness, border);
    DrawRectangle(x, y + height - thickness, width, thickness, border);
    DrawRectangle(x, y, thickness, height, border);
    DrawRectangle(x + width - thickness, y, thickness, height, border);
}

void DrawFontText(Font font, const char* text, Vector2 position, float size, Color tint, float spacing = 1.0f) {
    DrawTextEx(font, text, Vector2{roundf(position.x), roundf(position.y)},
        roundf(size), roundf(spacing), tint);
}

void DrawCenteredText(Font font, const char* text, float centerX, float y, float size, Color tint, float spacing = 1.0f) {
    size = roundf(size);
    spacing = roundf(spacing);
    centerX = roundf(centerX);
    y = roundf(y);
    const Vector2 dimensions = MeasureTextEx(font, text, size, spacing);
    DrawFontText(font, text, Vector2{roundf(centerX - dimensions.x * 0.5f), y}, size, tint, spacing);
}

std::vector<Note> BuildChart(float levelDuration, float sectionBreak, int level) {
    std::vector<Note> chart;
    int previousLane = -1;
    int beat = 0;

    for (float hitAt = 1.6f; hitAt < levelDuration - 0.8f; ++beat) {
        const float progress = hitAt / levelDuration;
        const float flightTime = GetNoteFlightTime(level, progress);
        int lane = GetRandomValue(0, LANE_COUNT - 1);
        if (lane == previousLane) lane = (lane + 1 + GetRandomValue(0, 2)) % LANE_COUNT;

        const float interval = GetNoteInterval(level, progress);
        const bool isPair = (hitAt >= sectionBreak + 1.0f && beat % 5 == 2);
        float holdDur = 0.0f;
        // Roughly 1 in 4 single notes becomes a hold note so rituals feel varied
        if (!isPair && beat >= 1 && beat % 4 == 1 && hitAt < levelDuration - 2.4f) {
            holdDur = 0.70f + GetRandomValue(0, 3) * 0.12f;
        }

        chart.push_back(Note{lane, hitAt, hitAt - flightTime, false, holdDur, false});
        previousLane = lane;

        if (isPair) {
            int secondLane = (lane + 1 + GetRandomValue(0, 2)) % LANE_COUNT;
            chart.push_back(Note{secondLane, hitAt, hitAt - flightTime, false, 0.0f, false});
        }

        // Leave breathing room after a hold note's tail before the next note arrives
        hitAt += interval + holdDur * 0.85f + GetRandomValue(-5, 5) * 0.008f;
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
        DrawTexturePro(blood, source, PixelAligned(destination), Vector2{0.0f, 0.0f},
            0.0f, Color{205, 45, 50, 230});
    }
}

void DrawMonsterThreat(const TextureSet& textures, int screenW, int screenH,
    float laneRight, float approach, float animationTime, bool walking) {
    const float panelX = std::min(laneRight + screenW * 0.006f, screenW * 0.99f);
    const float panelWidth = std::max(1.0f, screenW * 0.995f - panelX);
    const Rectangle doorPanel{panelX, screenH * 0.56f, panelWidth, screenH * 0.44f};
    const int frameSize = std::max(4, screenW / 240);
    DrawTiledTexture(textures.wall, doorPanel, GetDungeonTileSize(screenW, screenH), Color{135, 125, 125, 255});
    DrawPixelBorder(doorPanel, frameSize, Color{74, 57, 48, 255});

    const Rectangle window{doorPanel.x + doorPanel.width * 0.14f, doorPanel.y + doorPanel.height * 0.08f,
        doorPanel.width * 0.72f, doorPanel.height * 0.76f};
    DrawTiledTexture(textures.wall, window, GetDungeonTileSize(screenW, screenH), Color{105, 95, 98, 255});
    DrawRectangleRec(PixelAligned(window), Color{4, 4, 7, 150});
    DrawPixelBorder(window, std::max(3, frameSize / 2), Color{39, 31, 33, 255});
    approach = std::clamp(approach, 0.0f, 1.0f);

    if (textures.monsterSheet.id > 0) {
        const int frameWidth = textures.monsterSheet.width / MONSTER_SPRITE_COLUMNS;
        const int frameHeight = textures.monsterSheet.height / MONSTER_SPRITE_ROWS;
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
                DrawTexturePro(textures.monsterSheet, headSource,
                    PixelAligned(headDestination), Vector2{0.0f, 0.0f}, 0.0f,
                    Color{88, 70, 78, static_cast<unsigned char>(headAlpha * 255.0f)});
            }

            const float bodyAlpha = std::clamp(approach / 0.14f, 0.0f, 1.0f);
            if (bodyAlpha > 0.0f) {
                const Rectangle bodySource{frameX, 0.0f,
                    static_cast<float>(frameWidth), static_cast<float>(frameHeight)};
                const float startX = window.x + window.width * 0.5f;
                const float startY = window.y + window.height * 0.68f;
                const float centerY = startY + (screenH * 0.90f - startY) * approach;
                const float size = std::min(doorPanel.width * 0.88f,
                    screenH * (0.045f + approach * 0.28f));
                const Rectangle destination{startX - size * 0.5f, centerY - size * 0.5f,
                    size, size};
                DrawTexturePro(textures.monsterSheet, bodySource,
                    PixelAligned(destination), Vector2{0.0f, 0.0f}, 0.0f,
                    Color{220, 205, 210, static_cast<unsigned char>(bodyAlpha * 255.0f)});
            }
        }
    } else if (textures.monster.id > 0) {
        const float size = std::min(doorPanel.width * 0.88f,
            screenH * (0.045f + approach * 0.28f));
        const float centerX = doorPanel.x + doorPanel.width * 0.5f;
        const float centerY = doorPanel.y + doorPanel.height * 0.65f
            + (screenH * 0.90f - doorPanel.y - doorPanel.height * 0.65f) * approach;
        DrawTextureFit(textures.monster,
            Rectangle{centerX - size * 0.5f, centerY - size * 0.5f, size, size}, WHITE);
    }

    if (textures.chains.id > 0) {
        const Rectangle source{0.0f, 0.0f, static_cast<float>(textures.chains.width),
            static_cast<float>(textures.chains.height)};
        const unsigned char alpha = static_cast<unsigned char>((1.0f - approach) * 230.0f);
        for (int side = 0; side < 2; ++side) {
            const float x = doorPanel.x + doorPanel.width * (side == 0 ? 0.12f : 0.72f);
            DrawTexturePro(textures.chains, source,
                PixelAligned(Rectangle{x, doorPanel.y + doorPanel.height * 0.02f,
                    doorPanel.width * 0.16f, doorPanel.height * 0.9f}),
                Vector2{0.0f, 0.0f}, 0.0f, Color{205, 195, 195, alpha});
        }
    }
}

} // namespace

RhythmOutcome RunRhythmSection(int level, bool showTitleScreen) {
    TextureSet textures;
    textures.wall = LoadTextureIfPresent("maze/assets/wall.png");
    textures.floor = LoadTextureIfPresent("maze/assets/floor.png");
    textures.bones = LoadTextureIfPresent("maze/assets/bones.png");
    textures.chains = LoadTextureIfPresent("maze/assets/chains.png");
    textures.blood = LoadTextureIfPresent("maze/assets/blood_stain.png");
    textures.player = LoadTextureIfPresent("assets/player.png");
    textures.piano = LoadTextureIfPresent("rythm/assests/piano.png");
    const char* monsterSheetPaths[] = {
        "monster/assets/monster_sheet.png",
        "monster/assets/monster_stage_2.png",
        "monster/assets/monster_stage_3.png",
        "monster/assets/monster_stage_4.png",
        "monster/assets/monster_stage_5.png"
    };
    const char* jumpscarePaths[] = {
        "monster/assets/jumpscare_1.png",
        "monster/assets/jumpscare_stage_2.png",
        "monster/assets/jumpscare_stage_3.png",
        "monster/assets/jumpscare_stage_4.png",
        "monster/assets/jumpscare_stage_5.png"
    };
    const int monsterStage = std::clamp((level - 1) / 2, 0, 4);
    textures.monsterSheet = LoadTextureIfPresent(monsterSheetPaths[monsterStage]);
    textures.monster = LoadTextureIfPresent(jumpscarePaths[monsterStage]);

    SoundSet audio;
    audio.music = LoadMusicIfPresent("rythm/assests/horror_bg.mp3");
    audio.music.looping = true;
    if (audio.music.stream.buffer != nullptr) SetMusicVolume(audio.music, 0.48f);
    audio.chains = LoadSoundIfPresent("rythm/assests/tanweraman-chain-rattling-prison-370007.mp3");
    audio.death = LoadSoundIfPresent("rythm/assests/death_scare.mp3");

    CleanFont pixelFont = LoadPixelBitmapFont();

    const std::array<Color, LANE_COUNT> laneColors = {
        Color{118, 43, 48, 255}, Color{79, 58, 76, 255},
        Color{54, 72, 64, 255}, Color{125, 92, 56, 255}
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
            i % 3 == 0
        });
    }

    float levelDuration = GetRhythmDurationForLevel(level);
    float sectionBreak = levelDuration * 0.5f;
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
        chart = BuildChart(levelDuration, sectionBreak, level);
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
        const float boardY = screenH * 0.05f;
        const float boardH = screenH * 0.82f;
        const float laneW = boardW / LANE_COUNT;
        Rectangle pianoRect{};
        Rectangle pianoSource{};
        if (textures.piano.id > 0 && textures.piano.width > 0 && textures.piano.height > 0) {
            pianoSource = Rectangle{
                textures.piano.width * 0.28f, textures.piano.height * 0.14f,
                textures.piano.width * 0.44f, textures.piano.height * 0.78f
            };
            const float pianoMaxHeight = screenH * 0.13f;
            const float pianoMaxWidth = boardW * 0.72f;
            const float pianoScale = std::min(pianoMaxHeight / pianoSource.height,
                pianoMaxWidth / pianoSource.width);
            pianoRect = PixelAligned(Rectangle{
                screenW * 0.5f - pianoSource.width * pianoScale * 0.5f,
                boardY + boardH,
                pianoSource.width * pianoScale,
                pianoSource.height * pianoScale
            });
        }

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
                    if (note.resolved || note.holding) continue;
                    const float flightTime = GetNoteFlightTime(level, note.hitAt / levelDuration);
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
                    if (note.holdDuration > 0.0f) {
                        note.holding = true;
                        note.resolved = false;
                    } else {
                        note.resolved = true;
                    }
                    ++hits;
                    ++combo;
                    bestCombo = std::max(bestCombo, combo);
                    const int points = bestDistancePixels <= amazingRadiusPx ? 5
                        : (bestDistancePixels <= perfectRadiusPx ? 3
                            : (bestDistancePixels <= greatRadiusPx ? 2 : 1));
                    score += points;
                    if (note.holdDuration > 0.0f) judgement = "HOLD!";
                    else if (points == 5) judgement = "AMAZING  +5";
                    else if (points == 3) judgement = "PERFECT  +3";
                    else if (points == 2) judgement = "GREAT  +2";
                    else judgement = "GOOD  +1";
                    judgementTimer = 0.55f;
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

            // Update active hold notes and check missed notes
            for (Note& note : chart) {
                if (note.resolved) continue;

                if (note.holding) {
                    const bool keyHeld = IsKeyDown(keyCodes[note.lane][0])
                                      || IsKeyDown(keyCodes[note.lane][1])
                                      || dbg.autoHit;
                    laneFlashTimers[note.lane] = keyHeld ? 0.14f : laneFlashTimers[note.lane];
                    if (levelTimer >= note.hitAt + note.holdDuration) {
                        note.holding = false;
                        note.resolved = true;
                        score += 2;
                        judgement = "HOLD  +2";
                        judgementTimer = 0.45f;
                    } else if (!keyHeld) {
                        // Released early: end the hold cleanly without punishing the run
                        note.holding = false;
                        note.resolved = true;
                    }
                    continue;
                }

                const float flightTime = GetNoteFlightTime(level, note.hitAt / levelDuration);
                const float lateWindow = hitRadiusPixels * flightTime / hitDistance;
                if (levelTimer > note.hitAt + lateWindow) {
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
                    if (!note.resolved && !note.holding && levelTimer >= note.hitAt - 0.04f && levelTimer <= note.hitAt + 0.08f) {
                        if (note.holdDuration > 0.0f) note.holding = true;
                        else note.resolved = true;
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
            DrawDungeonBackdrop(textures, screenW, screenH, Color{5, 2, 4, 105});

            for (const TitleDecoration& decoration : titleDecorations) {
                const float x = decoration.x * screenW;
                const float y = decoration.y * screenH;
                if (decoration.chain && textures.chains.id > 0) {
                    const Rectangle source{0.0f, 0.0f, static_cast<float>(textures.chains.width), static_cast<float>(textures.chains.height)};
                    const Rectangle destination = PixelAligned(Rectangle{
                        x, y, screenW * 0.035f, screenH * 0.13f * decoration.scale
                    });
                    DrawTexturePro(textures.chains, source, destination, Vector2{0.0f, 0.0f},
                        0.0f, Color{190, 185, 185, 180});
                } else if (textures.bones.id > 0) {
                    const float size = screenH * 0.065f * decoration.scale;
                    const Rectangle source{0.0f, 0.0f, static_cast<float>(textures.bones.width), static_cast<float>(textures.bones.height)};
                    const Rectangle destination = PixelAligned(Rectangle{x, y, size, size * 0.68f});
                    DrawTexturePro(textures.bones, source, destination, Vector2{0.0f, 0.0f},
                        0.0f, Color{210, 205, 190, 175});
                }
            }

            const Rectangle titlePanel = PixelAligned(Rectangle{
                screenW * 0.06f, screenH * 0.19f, screenW * 0.88f, screenH * 0.32f
            });
            DrawPixelFrame(titlePanel, std::max(3, screenW / 320),
                Color{8, 3, 5, 205}, Color{105, 37, 39, 240});
            DrawCenteredText(pixelFont.font, "DANCE INTO THE HELL", screenW * 0.5f, screenH * 0.255f,
                screenW * 0.052f, Color{242, 226, 218, 255}, 2.5f);
            DrawCenteredText(pixelFont.font, TextFormat("LEVEL %d RITUAL. %.0f SECONDS. ONE CHANCE.", level, levelDuration), screenW * 0.5f,
                screenH * 0.405f, screenW * 0.018f, Color{213, 160, 157, 255}, 1.2f);

            const Rectangle startButton = PixelAligned(Rectangle{
                screenW * 0.32f, screenH * 0.72f, screenW * 0.36f, screenH * 0.105f
            });
            const bool hovered = CheckCollisionPointRec(mousePos, startButton);
            DrawPixelFrame(startButton, std::max(3, screenW / 320),
                hovered ? Color{72, 18, 22, 245} : Color{18, 9, 12, 235},
                hovered ? Color{180, 62, 62, 255} : Color{105, 37, 39, 255});
            DrawCenteredText(pixelFont.font, "BEGIN THE RITUAL", screenW * 0.5f,
                startButton.y + startButton.height * 0.30f, screenW * 0.026f, WHITE, 1.8f);
            DrawCenteredText(pixelFont.font, "PRESS ANY KEY TO BEGIN", screenW * 0.5f,
                screenH * 0.665f, screenW * 0.019f, Color{220, 92, 92, 255}, 1.5f);
            DrawCenteredText(pixelFont.font, "D/1  F/2  J/3  K/4: STRIKE THE SKULLS - HIT 50% TO SURVIVE  [Ctrl+Q: DEBUG]",
                screenW * 0.5f, screenH * 0.865f, screenH * 0.022f, Color{200, 190, 190, 255});

            if (dbg.enabled) {
                RhythmDebugStats titleStats{};
                titleStats.level = level;
                titleStats.difficultyLevel = GetRhythmDifficultyLevel(level);
                titleStats.duration = levelDuration;
                titleStats.hitRadiusPx = hitRadiusPixels;
                titleStats.twoPtRadiusPx = greatRadiusPx;
                titleStats.perfectRadiusPx = perfectRadiusPx;
                titleStats.amazingRadiusPx = amazingRadiusPx;
                RhythmDebugActions titleAct = DrawRhythmDebugPanel(
                    dbg, titleStats, pixelFont.font, screenW, screenH, mousePos, true);
                if (titleAct.selectedLevel > 0) {
                    level = titleAct.selectedLevel;
                    levelDuration = GetRhythmDurationForLevel(level);
                    sectionBreak = levelDuration * 0.5f;
                }
                if (titleAct.instantWin) {
                    closeAfterWin = true;
                } else if (titleAct.instantFail) {
                    closeAfterScare = true;
                }
            }
        } else if (state == ScreenState::PLAYING) {
            DrawDungeonBackdrop(textures, screenW, screenH, Color{4, 3, 6, 155});
            DrawRectangle(0, 0, static_cast<int>(leftPanelW), screenH, Color{9, 8, 12, 245});
            DrawRectangle(static_cast<int>(leftPanelW), 0, 4, screenH, Color{125, 36, 40, 235});
            DrawPixelBulb(boardX + boardW * 0.5f, boardY * 0.45f,
                std::max(2, screenH / 300), 1.0f - monsterApproach * 0.88f);

            const float panelTextX = screenW * 0.022f;
            const float hudSize = screenH * 0.025f;
            DrawFontText(pixelFont.font, TextFormat("LEVEL %d", level), Vector2{panelTextX, screenH * 0.07f}, hudSize * 1.15f, Color{236, 212, 188, 255});
            const bool secondSection = levelTimer >= sectionBreak;
            DrawFontText(pixelFont.font, secondSection ? "RITUAL II" : "RITUAL I",
                Vector2{panelTextX, screenH * 0.13f}, hudSize * 1.0f, Color{215, 72, 76, 255});
            DrawFontText(pixelFont.font, secondSection ? "CHOIR AWAKENS" : "FIRST VERSE",
                Vector2{panelTextX, screenH * 0.185f}, hudSize * 0.62f, Color{178, 162, 160, 255});

            const float timeLeft = std::max(0.0f, levelDuration - levelTimer);
            DrawFontText(pixelFont.font, TextFormat("%02d:%02d", static_cast<int>(timeLeft) / 60,
                static_cast<int>(timeLeft) % 60), Vector2{panelTextX, screenH * 0.29f}, hudSize * 1.45f, WHITE);
            DrawFontText(pixelFont.font, TextFormat("HITS  %d / %d", hits, totalNotes),
                Vector2{panelTextX, screenH * 0.39f}, hudSize * 0.72f, Color{130, 230, 165, 255});
            DrawFontText(pixelFont.font, TextFormat("MISSES  %d", misses),
                Vector2{panelTextX, screenH * 0.445f}, hudSize * 0.72f, Color{235, 108, 108, 255});
            DrawFontText(pixelFont.font, TextFormat("GOAL  %d / %d", requiredHits, totalNotes),
                Vector2{panelTextX, screenH * 0.50f}, hudSize * 0.68f, Color{212, 196, 168, 255});
            DrawFontText(pixelFont.font, TextFormat("SCORE  %d", score),
                Vector2{panelTextX, screenH * 0.59f}, hudSize * 0.76f, Color{238, 206, 138, 255});
            DrawFontText(pixelFont.font, TextFormat("COMBO  %d", combo),
                Vector2{panelTextX, screenH * 0.65f}, hudSize * 0.70f, Color{205, 188, 188, 255});
            DrawFontText(pixelFont.font, "D/1 F/2 J/3 K/4",
                Vector2{panelTextX, screenH * 0.77f}, hudSize * 0.60f, Color{220, 208, 196, 255});
            DrawFontText(pixelFont.font, "HIT ON THE KEYS",
                Vector2{panelTextX, screenH * 0.825f}, hudSize * 0.54f, Color{232, 188, 120, 255});
            DrawFontText(pixelFont.font, "50% TO UNLOCK",
                Vector2{panelTextX, screenH * 0.875f}, hudSize * 0.58f, Color{210, 88, 88, 255});

            // Pixel-framed highway in the maze's aged stone-and-iron palette
            DrawRectangle(static_cast<int>(boardX - 4), static_cast<int>(boardY - 4),
                static_cast<int>(boardW + 8), static_cast<int>(boardH + 8), Color{74, 57, 48, 245});
            DrawRectangle(static_cast<int>(boardX), static_cast<int>(boardY),
                static_cast<int>(boardW), static_cast<int>(boardH), Color{8, 8, 12, 248});

            DrawTiledTexture(textures.floor, Rectangle{boardX, boardY, boardW, boardH},
                GetDungeonTileSize(screenW, screenH), Color{155, 150, 150, 255});

            const std::array<const char*, LANE_COUNT> receptorLabels = {"D / 1", "F / 2", "J / 3", "K / 4"};
            for (int lane = 0; lane < LANE_COUNT; ++lane) {
                const float x = boardX + lane * laneW;
                const Rectangle laneRect = PixelAligned(Rectangle{x, boardY, laneW, boardH});
                Color shade = laneColors[lane];
                const float flash = std::clamp(laneFlashTimers[lane] / 0.22f, 0.0f, 1.0f);
                shade.a = static_cast<unsigned char>(textures.floor.id > 0
                    ? 24.0f + flash * 86.0f : 55.0f + flash * 125.0f);
                DrawRectangleRec(laneRect, shade);
                DrawRectangle(static_cast<int>(roundf(x)), static_cast<int>(roundf(boardY)),
                    2, static_cast<int>(roundf(boardH)), Color{55, 48, 47, 210});
            }
            DrawRectangle(static_cast<int>(roundf(boardX + boardW)), static_cast<int>(roundf(boardY)),
                2, static_cast<int>(roundf(boardH)), Color{55, 48, 47, 210});

            // Subtle target band + bright hit line centered straight through the keycap row
            DrawRectangleRec(PixelAligned(Rectangle{boardX, hitY - keyH * 0.5f, boardW, keyH}),
                Color{235, 215, 185, 26});
            DrawRectangle(static_cast<int>(roundf(boardX)), static_cast<int>(roundf(hitY)),
                static_cast<int>(roundf(boardW)), 3, Color{235, 215, 185, 240});

            // Draw pixel-boxed receptor keys directly on `hitY` (notes land right on top of them!)
            for (int lane = 0; lane < LANE_COUNT; ++lane) {
                const float x = boardX + lane * laneW;
                const Rectangle keyRec = PixelAligned(Rectangle{
                    x + 8.0f, hitY - keyH * 0.5f, laneW - 16.0f, keyH
                });
                bool noteInZone = false;
                for (const Note& note : chart) {
                    if (note.resolved || note.lane != lane) continue;
                    const float flightTime = GetNoteFlightTime(level, note.hitAt / levelDuration);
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

                DrawPixelFrame(keyRec, 3, keyBg, keyBorder);
                const float keyFontSize = roundf(screenH * 0.026f);
                const Vector2 labelSize = MeasureTextEx(pixelFont.font, receptorLabels[lane], keyFontSize, 1.0f);
                DrawCenteredText(pixelFont.font, receptorLabels[lane],
                    keyRec.x + keyRec.width * 0.5f, keyRec.y + (keyRec.height - labelSize.y) * 0.5f,
                    keyFontSize, keyFg);
            }

            const float progress = std::min(1.0f, levelTimer / levelDuration);
            for (const Note& note : chart) {
                if (note.resolved || levelTimer < note.spawnAt) continue;
                const float flightTime = GetNoteFlightTime(level, note.hitAt / levelDuration);
                const float rawHeadY = hitY - (note.hitAt - levelTimer) * hitDistance / flightTime;
                const float noteY = note.holding ? hitY : rawHeadY;
                const float centerX = boardX + note.lane * laneW + laneW * 0.5f;
                const float size = laneW * (0.38f + 0.06f * progress);

                // Draw trailing hold bar behind the skull when this is a hold note
                if (note.holdDuration > 0.0f) {
                    const float tailTime = note.hitAt + note.holdDuration;
                    const float tailY = hitY - (tailTime - levelTimer) * hitDistance / flightTime;
                    const float barTop = std::max(boardY, tailY);
                    const float barBot = noteY;
                    if (barBot > barTop) {
                        const float barW = laneW * 0.28f;
                        const Rectangle tailRec{centerX - barW * 0.5f, barTop, barW, barBot - barTop};
                        Color tailCol = note.holding ? Color{250, 224, 130, 225} : Color{215, 165, 95, 185};
                        DrawRectangleRec(tailRec, tailCol);
                        DrawRectangleLinesEx(tailRec, 2.0f, note.holding ? WHITE : Color{245, 220, 170, 220});
                    }
                }

                if (textures.bones.id > 0) {
                    const Rectangle source{0.0f, 0.0f, static_cast<float>(textures.bones.width), static_cast<float>(textures.bones.height)};
                    const Rectangle destination{centerX - size * 0.5f, noteY - size * 0.34f, size, size * 0.68f};
                    const float pulse = 1.0f + 0.07f * std::sin(GetTime() * 8.0);
                    DrawTexturePro(textures.bones, source, PixelAligned(Rectangle{destination.x, destination.y,
                        destination.width * pulse, destination.height * pulse}), Vector2{destination.width * 0.5f, destination.height * 0.5f},
                        0.0f, note.holding ? Color{255, 238, 175, 255} : WHITE);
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
                DrawCenteredText(pixelFont.font, judgement.c_str(), boardX + boardW * 0.5f,
                    boardY + boardH * 0.04f, screenH * 0.036f, judgementColor);
            }
            if (textures.blood.id > 0) {
                const Rectangle source{0.0f, 0.0f, static_cast<float>(textures.blood.width), static_cast<float>(textures.blood.height)};
                for (const BloodDrop& drop : bloodDrops) {
                    const float x = boardX + drop.x * boardW;
                    const float y = boardY + drop.y * boardH;
                    const float size = laneW * 0.20f * drop.scale;
                    DrawTexturePro(textures.blood, source,
                        PixelAligned(Rectangle{x - size * 0.5f, y - size * 0.34f, size, size * 0.68f}),
                        Vector2{0.0f, 0.0f}, 0.0f, Color{225, 210, 210, 220});
                }
            }
            if (textures.piano.id > 0) {
                DrawTexturePro(textures.piano, pianoSource, pianoRect,
                    Vector2{0.0f, 0.0f}, 0.0f, WHITE);
            }
            DrawMonsterThreat(textures, screenW, screenH, boardX + boardW,
                monsterApproach, monsterAnimationTimer, monsterStepping);
            DrawThreatBlood(textures.blood, scareBloodDrops, screenW, screenH);
            if (screenShake > 0.0f) {
                DrawRectangle(0, 0, screenW, screenH, Color{160, 0, 0, static_cast<unsigned char>(screenShake * 180.0f)});
            }

            // Debug radii overlay & Ctrl+D sidebar
            RhythmDebugStats dbgStats{};
            dbgStats.level = level;
            dbgStats.difficultyLevel = GetRhythmDifficultyLevel(level);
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
                DrawRhythmDebugRadii(boardX, boardW, hitY, pixelFont.font, dbgStats);
            }
            RhythmDebugActions dbgAct = DrawRhythmDebugPanel(
                dbg, dbgStats, pixelFont.font, screenW, screenH, mousePos, false);
            if (dbgAct.instantWin) {
                if (audio.music.stream.buffer != nullptr) StopMusicStream(audio.music);
                hits = totalNotes;
                closeAfterWin = true;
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
            DrawDungeonBackdrop(textures, screenW, screenH, Color{28, 0, 4, 190});
            if (textures.monster.id > 0) {
                const float scale = 1.0f + std::min(scareTimer, 1.0f) * 0.22f;
                const float drawW = screenW * 0.86f * scale;
                const float drawH = screenH * 0.92f * scale;
                DrawTextureFit(textures.monster, Rectangle{(screenW - drawW) * 0.5f,
                    (screenH - drawH) * 0.5f, drawW, drawH}, WHITE);
            }
            DrawRectangle(0, 0, screenW, screenH, Color{120, 0, 7, static_cast<unsigned char>(35 + 65 * std::fabs(std::sin(scareTimer * 24.0f)))});
            DrawCenteredText(pixelFont.font, "THE RITUAL CLAIMS YOU", screenW * 0.5f,
                screenH * 0.84f, screenW * 0.045f, Color{255, 226, 218, 255});
        } else if (state == ScreenState::WIN) {
            DrawDungeonBackdrop(textures, screenW, screenH, Color{8, 5, 7, 165});
            DrawCenteredText(pixelFont.font, "YOU SURVIVED THE RITUAL", screenW * 0.5f,
                screenH * 0.38f, screenW * 0.05f, Color{231, 211, 183, 255});
            DrawCenteredText(pixelFont.font, TextFormat("%d / %d bones struck   |   SCORE %d", hits, totalNotes, score),
                screenW * 0.5f, screenH * 0.50f, screenH * 0.033f, WHITE);
            DrawCenteredText(pixelFont.font, "RETURNING...", screenW * 0.5f,
                screenH * 0.61f, screenH * 0.024f, Color{206, 186, 186, 255});
        }

        EndDrawing();
    }

    if (audio.music.stream.buffer != nullptr) StopMusicStream(audio.music);
    if (textures.wall.id > 0) UnloadTexture(textures.wall);
    if (textures.floor.id > 0) UnloadTexture(textures.floor);
    if (textures.bones.id > 0) UnloadTexture(textures.bones);
    if (textures.chains.id > 0) UnloadTexture(textures.chains);
    if (textures.blood.id > 0) UnloadTexture(textures.blood);
    if (textures.player.id > 0) UnloadTexture(textures.player);
    if (textures.piano.id > 0) UnloadTexture(textures.piano);
    if (textures.monster.id > 0) UnloadTexture(textures.monster);
    if (textures.monsterSheet.id > 0) UnloadTexture(textures.monsterSheet);
    pixelFont.unload();
    if (audio.music.stream.buffer != nullptr) UnloadMusicStream(audio.music);
    if (audio.chains.frameCount > 0) UnloadSound(audio.chains);
    if (audio.death.frameCount > 0) UnloadSound(audio.death);

    if (WindowShouldClose()) return RhythmOutcome::WINDOW_CLOSED;
    if (aborted) return RhythmOutcome::ABORTED_TO_MENU;
    return closeAfterWin ? RhythmOutcome::WIN : RhythmOutcome::FAIL;
}
