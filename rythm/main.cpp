#include "raylib.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace {

constexpr float LEVEL_DURATION = 90.0f;
constexpr float SECTION_BREAK = 45.0f;
constexpr float GOOD_WINDOW = 0.30f;
constexpr float PERFECT_WINDOW = 0.085f;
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
    Texture2D floor{};
    Texture2D bones{};
    Texture2D chains{};
    Texture2D blood{};
    Texture2D player{};
    Texture2D playerSheet{};
    Texture2D monster{};
    Texture2D door{};
};

struct SoundSet {
    Music music{};
    Sound knife{};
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

std::vector<Note> BuildChart() {
    std::vector<Note> chart;
    int previousLane = -1;
    int beat = 0;

    for (float hitAt = 2.8f; hitAt < LEVEL_DURATION - 1.0f; ++beat) {
        const float progress = hitAt / LEVEL_DURATION;
        const float flightTime = 2.25f - 0.65f * progress;
        int lane = GetRandomValue(0, LANE_COUNT - 1);
        if (lane == previousLane) lane = (lane + 1 + GetRandomValue(0, 2)) % LANE_COUNT;

        chart.push_back(Note{lane, hitAt, hitAt - flightTime, false});
        previousLane = lane;

        if (hitAt >= SECTION_BREAK + 2.0f && beat % 5 == 2) {
            int secondLane = (lane + 1 + GetRandomValue(0, 2)) % LANE_COUNT;
            chart.push_back(Note{secondLane, hitAt, hitAt - flightTime, false});
        }

        const float interval = 0.94f - 0.37f * progress;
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

} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Dance Into Hell - Rhythm Ritual");
    SetWindowMinSize(800, 520);
    MaximizeWindow();
    SetTargetFPS(60);

    ChangeDirectory(GetApplicationDirectory());

    InitAudioDevice();
    TextureSet textures;
    textures.title = LoadTextureIfPresent("rythm/assests/title_bg.png", TEXTURE_FILTER_BILINEAR);
    if (textures.title.id == 0) {
        textures.title = LoadTextureIfPresent("assets/rythm/title_bg.png", TEXTURE_FILTER_BILINEAR);
    }
    textures.floor = LoadTextureIfPresent("maze/assets/floor.png");
    textures.bones = LoadTextureIfPresent("maze/assets/bones.png");
    textures.chains = LoadTextureIfPresent("maze/assets/chains.png");
    textures.blood = LoadTextureIfPresent("maze/assets/blood_stain.png");
    textures.player = LoadTextureIfPresent("assets/player.png");
    textures.playerSheet = LoadTextureIfPresent("assets/player_sheet.png");
    textures.monster = LoadTextureIfPresent("monster/assets/jumpscare_1.png", TEXTURE_FILTER_BILINEAR);
    textures.door = LoadTextureIfPresent("rythm/assests/creepydoorwithmonster.png", TEXTURE_FILTER_BILINEAR);

    SoundSet audio;
    audio.music = LoadMusicIfPresent("rythm/assests/horror_bg.mp3");
    audio.music.looping = true;
    if (audio.music.stream.buffer != nullptr) SetMusicVolume(audio.music, 0.48f);
    audio.knife = LoadSoundIfPresent("rythm/assests/musicholder-knife-stab-pull-260276.mp3");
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

    const std::array<Color, LANE_COUNT> laneColors = {
        Color{160, 32, 45, 255}, Color{104, 51, 135, 255},
        Color{32, 112, 91, 255}, Color{179, 105, 38, 255}
    };
    const std::array<int, LANE_COUNT> keyCodes = {KEY_D, KEY_F, KEY_J, KEY_K};
    const std::array<const char*, LANE_COUNT> keyLabels = {"D", "F", "J", "K"};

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

    ScreenState state = ScreenState::TITLE;
    std::vector<Note> chart;
    std::vector<BloodDrop> bloodDrops;
    float levelTimer = 0.0f;
    float scareTimer = 0.0f;
    float charStepTimer = 0.0f;
    float judgementTimer = 0.0f;
    float screenShake = 0.0f;
    int hits = 0;
    int misses = 0;
    int score = 0;
    int combo = 0;
    int bestCombo = 0;
    int consecutiveMisses = 0;
    int charLane = 1;
    std::array<float, LANE_COUNT> laneFlashTimers{};
    int totalNotes = 0;
    std::string judgement = "READY";
    bool closeAfterScare = false;

    auto startGame = [&]() {
        chart = BuildChart();
        bloodDrops.clear();
        levelTimer = 0.0f;
        scareTimer = 0.0f;
        charStepTimer = 0.0f;
        judgementTimer = 1.5f;
        screenShake = 0.0f;
        hits = 0;
        misses = 0;
        score = 0;
        combo = 0;
        bestCombo = 0;
        consecutiveMisses = 0;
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

    auto registerMiss = [&](int lane) {
        ++misses;
        combo = 0;
        ++consecutiveMisses;
        charLane = lane;
        judgement = "MISSED";
        judgementTimer = 0.65f;
        screenShake = 0.25f;
        if (consecutiveMisses % 3 == 0) PlaySoundIfReady(audio.chains);
    };

    auto failGame = [&]() {
        if (audio.music.stream.buffer != nullptr) StopMusicStream(audio.music);
        PlaySoundIfReady(audio.death);
        state = ScreenState::SCARE;
        scareTimer = 0.0f;
    };

    while (!WindowShouldClose() && !closeAfterScare) {
        const float dt = std::min(GetFrameTime(), 0.05f);
        const int screenW = GetScreenWidth();
        const int screenH = GetScreenHeight();
        const float leftPanelW = screenW * 0.17f;
        const float boardX = screenW * 0.195f;
        const float boardW = screenW * 0.58f;
        const float rightPanelX = screenW * 0.80f;
        const float rightPanelW = screenW * 0.18f;
        const float boardY = screenH * 0.07f;
        const float boardH = screenH * 0.86f;
        const float laneW = boardW / LANE_COUNT;
        const float hitY = boardY + boardH * 0.79f;
        const float hitDistance = hitY - boardY;
        const int requiredHits = static_cast<int>(std::ceil(totalNotes * 0.60f));

        if (state == ScreenState::TITLE) {
            const Rectangle startButton{
                screenW * 0.32f, screenH * 0.72f, screenW * 0.36f, screenH * 0.105f
            };
            const bool startClicked = CheckCollisionPointRec(GetMousePosition(), startButton)
                && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
            if (startClicked || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) startGame();
        } else if (state == ScreenState::PLAYING) {
            levelTimer += dt;
            if (audio.music.stream.buffer != nullptr) UpdateMusicStream(audio.music);
            charStepTimer = std::max(0.0f, charStepTimer - dt);
            judgementTimer = std::max(0.0f, judgementTimer - dt);
            screenShake = std::max(0.0f, screenShake - dt);
            for (float& flashTimer : laneFlashTimers) {
                flashTimer = std::max(0.0f, flashTimer - dt);
            }

            for (BloodDrop& drop : bloodDrops) {
                drop.y = std::min(drop.targetY, drop.y + drop.speed * dt);
            }

            for (int lane = 0; lane < LANE_COUNT; ++lane) {
                if (!IsKeyPressed(keyCodes[lane])) continue;
                charLane = lane;
                laneFlashTimers[lane] = 0.22f;
                int bestMatch = -1;
                float bestDistance = GOOD_WINDOW + 1.0f;
                int nearestOtherLane = -1;
                float otherDistance = GOOD_WINDOW + 1.0f;

                for (int i = 0; i < static_cast<int>(chart.size()); ++i) {
                    const Note& note = chart[i];
                    if (note.resolved) continue;
                    const float distance = std::fabs(note.hitAt - levelTimer);
                    const float flightTime = 2.25f - 0.65f * (note.hitAt / LEVEL_DURATION);
                    const float lateWindow = (boardY + boardH - hitY) * flightTime / hitDistance;
                    if (levelTimer < note.hitAt - GOOD_WINDOW || levelTimer > note.hitAt + lateWindow) continue;
                    if (note.lane == lane && distance < bestDistance) {
                        bestMatch = i;
                        bestDistance = distance;
                    } else if (note.lane != lane && distance < otherDistance) {
                        nearestOtherLane = i;
                        otherDistance = distance;
                    }
                }

                charStepTimer = 0.34f;
                if (bestMatch >= 0) {
                    Note& note = chart[bestMatch];
                    note.resolved = true;
                    ++hits;
                    ++combo;
                    bestCombo = std::max(bestCombo, combo);
                    consecutiveMisses = 0;
                    const bool perfect = bestDistance <= PERFECT_WINDOW;
                    score += perfect ? 3 : 1;
                    judgement = perfect ? "PERFECT  +3" : "GOOD  +1";
                    judgementTimer = 0.55f;
                    if (perfect) {
                        PlaySoundIfReady(audio.knife);
                    }
                    bloodDrops.push_back(BloodDrop{
                        GetRandomValue(18, 82) / 100.0f, 0.0f,
                        GetRandomValue(25, 78) / 100.0f,
                        GetRandomValue(55, 100) / 100.0f,
                        GetRandomValue(65, 110) / 100.0f
                    });
                } else if (nearestOtherLane >= 0) {
                    Note& note = chart[nearestOtherLane];
                    if (!note.resolved) {
                        note.resolved = true;
                        registerMiss(lane);
                    }
                } else {
                    judgement = "OFF BEAT";
                    judgementTimer = 0.45f;
                }
            }

            for (Note& note : chart) {
                const float flightTime = 2.25f - 0.65f * (note.hitAt / LEVEL_DURATION);
                const float lateWindow = (boardY + boardH - hitY) * flightTime / hitDistance;
                if (!note.resolved && levelTimer > note.hitAt + lateWindow) {
                    note.resolved = true;
                    registerMiss(note.lane);
                }
            }

            const int pending = CountPending(chart);
            if (hits + pending < requiredHits) {
                failGame();
            } else if (levelTimer >= LEVEL_DURATION && pending == 0) {
                if (audio.music.stream.buffer != nullptr) StopMusicStream(audio.music);
                state = ScreenState::WIN;
            }
        } else if (state == ScreenState::SCARE) {
            scareTimer += dt;
            if (scareTimer >= 2.4f) closeAfterScare = true;
        } else if (state == ScreenState::WIN) {
            if (IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                state = ScreenState::TITLE;
            }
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
            DrawCenteredText(horrorFont, "TWO RITUALS. NINETY SECONDS. ONE CHANCE.", screenW * 0.5f,
                screenH * 0.405f, screenW * 0.018f, Color{213, 160, 157, 255}, 1.2f);

            const Rectangle startButton{
                screenW * 0.32f, screenH * 0.72f, screenW * 0.36f, screenH * 0.105f
            };
            const bool hovered = CheckCollisionPointRec(GetMousePosition(), startButton);
            DrawRectangleRec(startButton, hovered ? Color{142, 17, 25, 245} : Color{53, 7, 11, 235});
            DrawRectangleLinesEx(startButton, 3.0f, hovered ? Color{255, 104, 104, 255} : Color{174, 33, 39, 255});
            DrawCenteredText(horrorFont, "BEGIN THE RITUAL", screenW * 0.5f,
                startButton.y + startButton.height * 0.30f, screenW * 0.026f, WHITE, 1.8f);
            DrawCenteredText(GetFontDefault(), "D / F / J / K to strike   |   Hit at least 60% of the bones",
                screenW * 0.5f, screenH * 0.865f, screenH * 0.022f, Color{200, 190, 190, 255});
        } else if (state == ScreenState::PLAYING) {
            DrawRectangle(0, 0, screenW, screenH, Color{4, 4, 6, 255});
            DrawRectangle(0, 0, static_cast<int>(leftPanelW), screenH, Color{9, 8, 10, 255});
            DrawRectangle(static_cast<int>(rightPanelX), 0, screenW - static_cast<int>(rightPanelX), screenH, Color{8, 6, 8, 255});
            DrawRectangleLines(static_cast<int>(leftPanelW - 1), 0, 1, screenH, Color{88, 23, 27, 255});
            DrawRectangleLines(static_cast<int>(rightPanelX - 1), 0, 1, screenH, Color{88, 23, 27, 255});

            const float panelTextX = screenW * 0.025f;
            const float hudSize = screenH * 0.026f;
            DrawFontText(horrorFont, "LEVEL 1", Vector2{panelTextX, screenH * 0.07f}, hudSize * 1.15f, Color{224, 199, 186, 255});
            const bool secondSection = levelTimer >= SECTION_BREAK;
            DrawFontText(horrorFont, secondSection ? "RITUAL II" : "RITUAL I",
                Vector2{panelTextX, screenH * 0.13f}, hudSize * 1.05f, Color{192, 53, 57, 255});
            DrawFontText(GetFontDefault(), secondSection ? "THE CHOIR AWAKENS" : "THE FIRST VERSE",
                Vector2{panelTextX, screenH * 0.185f}, hudSize * 0.62f, Color{170, 155, 155, 255});

            const float timeLeft = std::max(0.0f, LEVEL_DURATION - levelTimer);
            DrawFontText(horrorFont, TextFormat("%02d:%02d", static_cast<int>(timeLeft) / 60,
                static_cast<int>(timeLeft) % 60), Vector2{panelTextX, screenH * 0.29f}, hudSize * 1.45f, WHITE);
            DrawFontText(GetFontDefault(), TextFormat("HITS  %d / %d", hits, totalNotes),
                Vector2{panelTextX, screenH * 0.39f}, hudSize * 0.75f, Color{130, 224, 156, 255});
            DrawFontText(GetFontDefault(), TextFormat("MISSES  %d", misses),
                Vector2{panelTextX, screenH * 0.445f}, hudSize * 0.75f, Color{224, 106, 106, 255});
            DrawFontText(GetFontDefault(), TextFormat("GOAL  %d / %d", requiredHits, totalNotes),
                Vector2{panelTextX, screenH * 0.50f}, hudSize * 0.67f, Color{194, 180, 161, 255});
            DrawFontText(GetFontDefault(), TextFormat("SCORE  %d", score),
                Vector2{panelTextX, screenH * 0.59f}, hudSize * 0.78f, Color{230, 202, 142, 255});
            DrawFontText(GetFontDefault(), TextFormat("COMBO  %d", combo),
                Vector2{panelTextX, screenH * 0.65f}, hudSize * 0.68f, Color{198, 180, 180, 255});
            DrawFontText(GetFontDefault(), "D     F     J     K",
                Vector2{panelTextX, screenH * 0.81f}, hudSize * 0.55f, Color{190, 180, 180, 255});
            DrawFontText(GetFontDefault(), "60% TO SURVIVE",
                Vector2{panelTextX, screenH * 0.87f}, hudSize * 0.56f, Color{190, 75, 75, 255});

            DrawRectangle(static_cast<int>(boardX - 3), static_cast<int>(boardY - 3),
                static_cast<int>(boardW + 6), static_cast<int>(boardH + 6), Color{83, 18, 22, 255});
            DrawRectangle(static_cast<int>(boardX), static_cast<int>(boardY),
                static_cast<int>(boardW), static_cast<int>(boardH), Color{13, 11, 12, 255});

            for (int lane = 0; lane < LANE_COUNT; ++lane) {
                const float x = boardX + lane * laneW;
                const Rectangle laneRect{x, boardY, laneW, boardH};
                if (textures.floor.id > 0) {
                    DrawTextureFit(textures.floor, laneRect, Color{118, 118, 118, 255});
                } else {
                    DrawRectangleRec(laneRect, Color{30, 25, 27, 255});
                }
                Color shade = laneColors[lane];
                const float flash = std::clamp(laneFlashTimers[lane] / 0.22f, 0.0f, 1.0f);
                shade.a = static_cast<unsigned char>(67.0f + flash * 150.0f);
                DrawRectangleRec(laneRect, shade);

                if (textures.blood.id > 0) {
                    for (int mark = 0; mark < 3; ++mark) {
                        const float stainY = boardY + boardH * (0.25f + mark * 0.19f);
                        const Rectangle source{0.0f, 0.0f, static_cast<float>(textures.blood.width), static_cast<float>(textures.blood.height)};
                        const Rectangle destination{x + laneW * (0.19f + (mark % 2) * 0.38f), stainY,
                            laneW * 0.42f, laneW * 0.32f};
                        DrawTexturePro(textures.blood, source, destination, Vector2{destination.width * 0.5f, destination.height * 0.5f},
                            mark * 17.0f, Color{190, 175, 175, 105});
                    }
                }

                DrawCenteredText(GetFontDefault(), keyLabels[lane], x + laneW * 0.5f,
                    hitY + screenH * 0.048f, screenH * 0.036f, Color{229, 207, 200, 255});
            }

            const float progress = std::min(1.0f, levelTimer / LEVEL_DURATION);
            for (const Note& note : chart) {
                if (note.resolved || levelTimer < note.spawnAt) continue;
                const float flightTime = 2.25f - 0.65f * (note.hitAt / LEVEL_DURATION);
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

            const float characterX = boardX + charLane * laneW + laneW * 0.5f;
            const float characterBaseY = hitY + screenH * 0.025f;
            const float characterW = laneW * 0.72f;
            if (charStepTimer > 0.0f && textures.playerSheet.id > 0) {
                const int columns = 8;
                const int rows = 3;
                const float frameW = static_cast<float>(textures.playerSheet.width) / columns;
                const float frameH = static_cast<float>(textures.playerSheet.height) / rows;
                const int frame = static_cast<int>((0.34f - charStepTimer) * 18.0f) % columns;
                const Rectangle source{frame * frameW, 0.0f, frameW, frameH};
                const float characterH = characterW * frameH / frameW;
                DrawTexturePro(textures.playerSheet, source, Rectangle{characterX - characterW * 0.5f,
                    characterBaseY - characterH, characterW, characterH}, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
            } else if (textures.player.id > 0) {
                const float characterH = characterW * textures.player.height / textures.player.width;
                DrawTextureFit(textures.player, Rectangle{characterX - characterW * 0.5f,
                    characterBaseY - characterH, characterW, characterH}, WHITE);
            }

            const Rectangle doorPanel{rightPanelX + screenW * 0.012f, screenH * 0.07f,
                rightPanelW - screenW * 0.024f, screenH * 0.78f};
            DrawRectangleRec(doorPanel, Color{28, 20, 20, 255});
            if (textures.door.id > 0) {
                const float cropWidth = std::min(static_cast<float>(textures.door.width), textures.door.height * 0.72f);
                const Rectangle source{(textures.door.width - cropWidth) * 0.5f, 0.0f, cropWidth, static_cast<float>(textures.door.height)};
                DrawTexturePro(textures.door, source, doorPanel, Vector2{0.0f, 0.0f}, 0.0f, Color{190, 190, 190, 255});
            }
            DrawRectangleRec(doorPanel, Color{10, 5, 8, 65});
            if (textures.monster.id > 0) {
                const float cropWidth = std::min(static_cast<float>(textures.monster.width), textures.monster.height * 0.82f);
                const Rectangle source{(textures.monster.width - cropWidth) * 0.5f, 0.0f, cropWidth, static_cast<float>(textures.monster.height)};
                const float brightness = consecutiveMisses >= 3 ? 255.0f : std::max(115.0f, 250.0f - hits * 2.0f);
                const Color monsterTint{static_cast<unsigned char>(brightness), static_cast<unsigned char>(brightness),
                    static_cast<unsigned char>(brightness), static_cast<unsigned char>(consecutiveMisses >= 3 ? 255 : 220)};
                const Rectangle monsterRect{doorPanel.x + doorPanel.width * 0.09f, doorPanel.y + doorPanel.height * 0.22f,
                    doorPanel.width * 0.82f, doorPanel.height * 0.64f};
                DrawTexturePro(textures.monster, source, monsterRect, Vector2{0.0f, 0.0f}, 0.0f, monsterTint);
            }
            if (textures.chains.id > 0) {
                const Rectangle source{0.0f, 0.0f, static_cast<float>(textures.chains.width), static_cast<float>(textures.chains.height)};
                const float chainW = doorPanel.width * 0.16f;
                const float chainH = doorPanel.height * 0.56f;
                const unsigned char chainAlpha = consecutiveMisses >= 3 ? 255 : 190;
                for (int side = 0; side < 2; ++side) {
                    const float x = doorPanel.x + doorPanel.width * (side == 0 ? 0.06f : 0.78f);
                    DrawTexturePro(textures.chains, source, Rectangle{x, doorPanel.y + doorPanel.height * 0.02f, chainW, chainH},
                        Vector2{0.0f, 0.0f}, 0.0f, Color{215, 205, 205, chainAlpha});
                }
            }
            if (textures.blood.id > 0) {
                const Rectangle source{0.0f, 0.0f, static_cast<float>(textures.blood.width), static_cast<float>(textures.blood.height)};
                for (const BloodDrop& drop : bloodDrops) {
                    const float x = doorPanel.x + drop.x * doorPanel.width;
                    const float y = doorPanel.y + drop.y * doorPanel.height;
                    const float size = doorPanel.width * 0.20f * drop.scale;
                    const Rectangle destination{x - size * 0.5f, y - size * 0.34f, size, size * 0.68f};
                    DrawTexturePro(textures.blood, source, destination, Vector2{size * 0.5f, size * 0.34f},
                        0.0f, Color{225, 210, 210, 220});
                }
            }
            DrawRectangleLinesEx(doorPanel, 3.0f, Color{125, 29, 34, 255});
            DrawCenteredText(horrorFont, "THE CHAINED ONE", rightPanelX + rightPanelW * 0.5f,
                screenH * 0.88f, screenH * 0.023f, Color{206, 164, 157, 255});
            if (consecutiveMisses >= 3) {
                DrawCenteredText(GetFontDefault(), "THE CHAINS ARE BREAKING", rightPanelX + rightPanelW * 0.5f,
                    screenH * 0.92f, screenH * 0.017f, Color{244, 64, 64, 255});
            }

            if (judgementTimer > 0.0f) {
                const Color judgementColor = judgement.find("PERFECT") != std::string::npos
                    ? Color{255, 223, 163, 255}
                    : (judgement.find("MISSED") != std::string::npos ? Color{238, 80, 80, 255} : WHITE);
                DrawCenteredText(horrorFont, judgement.c_str(), boardX + boardW * 0.5f,
                    boardY + boardH * 0.04f, screenH * 0.033f, judgementColor);
            }
            if (screenShake > 0.0f) {
                DrawRectangle(0, 0, screenW, screenH, Color{160, 0, 0, static_cast<unsigned char>(screenShake * 180.0f)});
            }
        } else if (state == ScreenState::SCARE) {
            DrawRectangle(0, 0, screenW, screenH, Color{35, 0, 4, 255});
            if (textures.monster.id > 0) {
                const float scale = 1.0f + std::min(scareTimer, 1.0f) * 0.22f;
                const float drawW = screenW * 0.86f * scale;
                const float drawH = screenH * 0.92f * scale;
                DrawTextureFit(textures.monster, Rectangle{(screenW - drawW) * 0.5f, (screenH - drawH) * 0.5f,
                    drawW, drawH}, WHITE);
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
            DrawCenteredText(GetFontDefault(), "Press ENTER or click to return", screenW * 0.5f,
                screenH * 0.61f, screenH * 0.024f, Color{206, 186, 186, 255});
        }

        EndDrawing();
    }

    if (audio.music.stream.buffer != nullptr) StopMusicStream(audio.music);
    if (textures.title.id > 0) UnloadTexture(textures.title);
    if (textures.floor.id > 0) UnloadTexture(textures.floor);
    if (textures.bones.id > 0) UnloadTexture(textures.bones);
    if (textures.chains.id > 0) UnloadTexture(textures.chains);
    if (textures.blood.id > 0) UnloadTexture(textures.blood);
    if (textures.player.id > 0) UnloadTexture(textures.player);
    if (textures.playerSheet.id > 0) UnloadTexture(textures.playerSheet);
    if (textures.monster.id > 0) UnloadTexture(textures.monster);
    if (textures.door.id > 0) UnloadTexture(textures.door);
    if (customFontLoaded) UnloadFont(horrorFont);
    if (audio.music.stream.buffer != nullptr) UnloadMusicStream(audio.music);
    if (audio.knife.frameCount > 0) UnloadSound(audio.knife);
    if (audio.chains.frameCount > 0) UnloadSound(audio.chains);
    if (audio.death.frameCount > 0) UnloadSound(audio.death);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
