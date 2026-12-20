#include "confessor.hpp"
#include "dialogues.hpp"
#include "lore.hpp"
#include "../debug/confessor_debug.hpp"
#include "../debug/debug_ui.hpp"
#include "../ui_fonts.hpp"
#include "raylib.h"

#include <cmath>
#include <string>
#include <vector>

using namespace std;

// =============================================================================
// Simple asset bundle for the Confessor room
// =============================================================================

struct ConfessorAssets {
    Texture2D bg{};
    Texture2D confessor{};
    Texture2D paper{};

    CleanFont serifFont;
    CleanFont sansFont;

    Music drone{};
    bool hasDrone = false;

    Sound tapeClick{};
    Sound tapeStop{};
    Sound paperPick{};
    Sound paperPut{};
    Sound stampConfirm{};
    Sound bellToll{};
    Sound wrongGavel{};
    Sound typeTick{};
    Sound heartbeat{};
};

static string findConfessorAsset(const string& path) {
    if (FileExists(path.c_str())) return path;
    string parent = "../" + path;
    if (FileExists(parent.c_str())) return parent;
    return path;
}

static Sound loadOptSound(const string& path, float volume) {
    string full = findConfessorAsset(path);
    if (!FileExists(full.c_str())) return Sound{};
    Sound s = LoadSound(full.c_str());
    SetSoundVolume(s, volume);
    return s;
}

static Texture2D loadOptTexture(const string& path) {
    string full = findConfessorAsset(path);
    if (!FileExists(full.c_str())) return Texture2D{};
    Texture2D t = LoadTexture(full.c_str());
    // Nearest-neighbor keeps our retro pixel art sharp instead of blurry
    if (t.id > 0) SetTextureFilter(t, TEXTURE_FILTER_POINT);
    return t;
}

static ConfessorAssets loadConfessorAssets() {
    ConfessorAssets a;
    a.bg = loadOptTexture("confessor/assets/confessional_bg.png");
    a.confessor = loadOptTexture("confessor/assets/confessor_sprite.png");
    a.paper = loadOptTexture("confessor/assets/paper_note.png");

    a.serifFont = LoadCleanSerifFont(52);
    a.sansFont = LoadCleanSansFont(36);

    string dronePath = findConfessorAsset("confessor/sounds/confessor_drone.wav");
    if (FileExists(dronePath.c_str())) {
        a.drone = LoadMusicStream(dronePath.c_str());
        a.drone.looping = true;
        SetMusicVolume(a.drone, 0.36f);
        PlayMusicStream(a.drone);
        a.hasDrone = true;
    }

    a.tapeClick = loadOptSound("confessor/sounds/tape_click.wav", 0.72f);
    a.tapeStop = loadOptSound("confessor/sounds/tape_stop.wav", 0.78f);
    a.paperPick = loadOptSound("confessor/sounds/paper_pick.wav", 0.65f);
    a.paperPut = loadOptSound("confessor/sounds/paper_put.wav", 0.60f);
    a.stampConfirm = loadOptSound("confessor/sounds/stamp_confirm.wav", 0.78f);
    a.bellToll = loadOptSound("confessor/sounds/absolution_bell.wav", 0.78f);
    a.wrongGavel = loadOptSound("confessor/sounds/wrong_gavel.wav", 0.85f);
    a.typeTick = loadOptSound("confessor/sounds/type_tick.wav", 0.22f);
    a.heartbeat = loadOptSound("confessor/sounds/confessor_heartbeat.wav", 0.52f);
    return a;
}

static void unloadConfessorAssets(ConfessorAssets& a) {
    if (a.bg.id > 0) UnloadTexture(a.bg);
    if (a.confessor.id > 0) UnloadTexture(a.confessor);
    if (a.paper.id > 0) UnloadTexture(a.paper);

    a.serifFont.unload();
    a.sansFont.unload();

    if (a.hasDrone) {
        StopMusicStream(a.drone);
        UnloadMusicStream(a.drone);
    }

    Sound* sfxList[] = {
        &a.tapeClick, &a.tapeStop, &a.paperPick, &a.paperPut,
        &a.stampConfirm, &a.bellToll, &a.wrongGavel, &a.typeTick, &a.heartbeat
    };
    for (Sound* s : sfxList) {
        if (s->frameCount > 0) UnloadSound(*s);
    }
}

static void playSfx(const Sound& s) {
    if (s.frameCount > 0) PlaySound(s);
}

// =============================================================================
// Simple text & layout helpers
// =============================================================================

static Vector2 getMouseRenderPos(int w, int h) {
    Vector2 m = GetMousePosition();
    if (GetScreenWidth() > 0 && GetScreenHeight() > 0) {
        m.x *= (float)w / GetScreenWidth();
        m.y *= (float)h / GetScreenHeight();
    }
    return m;
}

// Draws word-wrapped text inside a rectangle and returns the bottom Y reached.
static float drawWrappedText(Font font, const string& text, Rectangle box,
                             float fontSize, float lineHeight, Color color, float spacing = 1.0f) {
    float x = box.x;
    float y = box.y;
    string word;
    string line;

    auto flushLine = [&]() {
        if (!line.empty()) {
            DrawTextEx(font, line.c_str(), {x, y}, fontSize, spacing, color);
        }
        y += lineHeight;
        line.clear();
    };

    for (size_t i = 0; i <= text.size(); i++) {
        char c = (i < text.size()) ? text[i] : ' ';
        if (c == '\n') {
            string candidate = line.empty() ? word : (line + " " + word);
            float cw = MeasureTextEx(font, candidate.c_str(), fontSize, spacing).x;
            if (!line.empty() && cw > box.width) {
                flushLine();
                line = word;
            } else {
                line = candidate;
            }
            word.clear();
            flushLine();
            continue;
        }

        if (c == ' ') {
            if (!word.empty()) {
                string candidate = line.empty() ? word : (line + " " + word);
                float cw = MeasureTextEx(font, candidate.c_str(), fontSize, spacing).x;
                if (!line.empty() && cw > box.width) {
                    flushLine();
                    line = word;
                } else {
                    line = candidate;
                }
                word.clear();
            }
        } else {
            word.push_back(c);
        }
    }

    if (!line.empty()) {
        DrawTextEx(font, line.c_str(), {x, y}, fontSize, spacing, color);
        y += lineHeight;
    }
    return y;
}

static void drawCenteredStr(Font font, const char* text, float cx, float y,
                            float size, Color color, float spacing = 1.2f) {
    Vector2 sz = MeasureTextEx(font, text, size, spacing);
    DrawTextEx(font, text, {cx - sz.x * 0.5f, y}, size, spacing, color);
}

// =============================================================================
// Shared room visuals: background, breathing Confessor, cassette tape bar
// =============================================================================

static void drawConfessorRoom(const ConfessorAssets& a, int w, int h, float timeSec,
                              float tension, float wrongShake, bool reelsSpinning,
                              const char* chapterLabel) {
    // Small shake when the player gets an answer wrong
    float sx = wrongShake > 0.0f ? (float)GetRandomValue(-10, 10) * wrongShake : 0.0f;
    float sy = wrongShake > 0.0f ? (float)GetRandomValue(-6, 6) * wrongShake : 0.0f;

    ClearBackground(BLACK);

    // 1. Background room (cover-fit to window)
    if (a.bg.id > 0) {
        float fitW = (float)w / a.bg.width;
        float fitH = (float)h / a.bg.height;
        float s = fitW > fitH ? fitW : fitH;
        float dw = a.bg.width * s;
        float dh = a.bg.height * s;
        DrawTexturePro(a.bg, {0, 0, (float)a.bg.width, (float)a.bg.height},
                       {(w - dw) * 0.5f + sx, (h - dh) * 0.5f + sy, dw, dh},
                       {0, 0}, 0.0f, WHITE);
    }

    // 2. Hooded Confessor seated behind the wooden table
    if (a.confessor.id > 0) {
        float breath = sinf(timeSec * (1.25f + tension * 0.6f)) * 4.5f;
        float tilt = sinf(timeSec * 0.55f) * (1.1f + tension * 1.6f);
        float sprH = h * 0.64f;
        float sprW = sprH * ((float)a.confessor.width / a.confessor.height);
        // Bottom edge rests cleanly behind the desk horizon (~72% down screen)
        float cx = w * 0.5f + sx;
        float baseY = h * 0.755f + sy + breath;

        // Subtle dark shadow behind him so he settles into the room
        DrawEllipse((int)cx, (int)(h * 0.73f), sprW * 0.44f, h * 0.05f, {0, 0, 0, 130});

        Color tint = tension > 0.5f ? Color{255, 222, 212, 255} : WHITE;
        Rectangle src = {0, 0, (float)a.confessor.width, (float)a.confessor.height};
        Rectangle dst = {cx, baseY - sprH * 0.5f, sprW, sprH};
        DrawTexturePro(a.confessor, src, dst, {sprW * 0.5f, sprH * 0.5f}, tilt, tint);

        // Faint glowing ember eyes intensify slightly with tension
        unsigned char eyeAlpha = (unsigned char)(65 + 75 * tension + 22 * sinf(timeSec * 3.1f));
        Color eyeGlow = tension > 0.7f ? Color{255, 55, 45, eyeAlpha} : Color{255, 145, 70, eyeAlpha};
        float eyeY = baseY - sprH * 0.715f;
        float eyeGap = sprW * 0.068f;
        DrawCircle((int)(cx - eyeGap), (int)eyeY, sprW * 0.014f, eyeGlow);
        DrawCircle((int)(cx + eyeGap), (int)eyeY, sprW * 0.014f, eyeGlow);
    }

    // 3. Flickering warm hanging-lamp overlay
    float flicker = 0.05f + 0.03f * sinf(timeSec * 9.7f) + 0.02f * cosf(timeSec * 15.1f);
    DrawRectangle(0, 0, w, h, {0, 0, 0, (unsigned char)(flicker * 255.0f)});

    // Soft side vignette bars for claustrophobic booth feel
    DrawRectangleGradientH(0, 0, w / 5, h, {0, 0, 0, 155}, BLANK);
    DrawRectangleGradientH(w - w / 5, 0, w / 5, h, BLANK, {0, 0, 0, 155});

    // 4. Top FNAF-6 style audio-log strip
    float barH = h * 0.062f;
    DrawRectangle(0, 0, w, (int)barH, {10, 8, 10, 210});
    DrawLineEx({0, barH}, {(float)w, barH}, 1.5f, {110, 76, 54, 180});

    float recX = 24.0f;
    float recY = barH * 0.5f;
    bool blinkOn = ((int)(timeSec * 2.0f) % 2 == 0) && reelsSpinning;
    DrawCircle((int)recX, (int)recY, 6.0f, blinkOn ? Color{225, 45, 45, 255} : Color{85, 25, 25, 220});
    DrawTextEx(a.sansFont.font, reelsSpinning ? "REC  AUDIO LOG" : "TAPE PAUSED",
               {recX + 16.0f, recY - 10.0f}, 18.0f, 1.2f, {220, 200, 175, 240});

    // Two tiny spinning cassette reels on the right
    float reelY = barH * 0.5f;
    float spin = reelsSpinning ? timeSec * 180.0f : 0.0f;
    for (int i = 0; i < 2; i++) {
        float rx = w - 82.0f + i * 38.0f;
        DrawCircleLines((int)rx, (int)reelY, 10.0f, {185, 160, 130, 210});
        for (int spoke = 0; spoke < 3; spoke++) {
            float ang = (spin + spoke * 120.0f) * DEG2RAD;
            DrawLineEx({rx, reelY}, {rx + cosf(ang) * 8.0f, reelY + sinf(ang) * 8.0f},
                       1.8f, {205, 180, 145, 220});
        }
    }

    drawCenteredStr(a.serifFont.font, chapterLabel, w * 0.5f, barH * 0.5f - 12.0f,
                    22.0f, {236, 214, 178, 255}, 1.4f);
}

// =============================================================================
// Desk papers (clickable thumbnails) + expanded reading view
// =============================================================================

static vector<LoreNote> getNotesByArchiveFilter(const NotesSaveData& save, int level, bool showArchive) {
    vector<LoreNote> list;
    for (const string& id : save.collectedNoteIds) {
        const LoreNote* note = FindLoreNoteById(id);
        if (!note) continue;
        if (!showArchive && note->level == level) list.push_back(*note);
        if (showArchive && note->level < level) list.push_back(*note);
    }
    // Safety fallback: if a player reached the confessor via debug jump with zero saved notes,
    // show the level's notes so the confessor scene is never unplayable.
    if (!showArchive && list.empty()) {
        return GetNotesForLevel(level);
    }
    return list;
}

// Draws the clickable paper cards across the wooden desk and returns index clicked (or -1).
static int drawDeskPapers(const ConfessorAssets& a, const vector<LoreNote>& papers,
                          int w, int h, float scale, Vector2 mouse,
                          bool showArchive, bool hasArchive, bool* outToggleArchive) {
    int clicked = -1;
    if (outToggleArchive) *outToggleArchive = false;

    float deskTop = h * 0.76f;
    float cardH = h * 0.195f;
    float cardW = cardH * 0.74f;
    float gap = 14.0f * scale;

    int count = (int)papers.size();
    float maxRowW = w * 0.76f;
    if (count > 0 && count * (cardW + gap) > maxRowW) {
        float fit = maxRowW / count;
        cardW = fit - gap * 0.6f;
        if (cardW < 76.0f * scale) cardW = 76.0f * scale;
        cardH = cardW * 1.28f;
    }

    float totalW = count > 0 ? count * cardW + (count - 1) * gap : 0.0f;
    float startX = (w - totalW) * 0.5f + 40.0f * scale; // nudged right clear of cassette deck

    // Small instruction label above the desk
    const char* deskLabel = showArchive
        ? "ARCHIVE FOLDER  (Click any paper to read closely)"
        : "COLLECTED NOTES ON DESK  (Click any paper to expand)";
    drawCenteredStr(a.sansFont.font, deskLabel, w * 0.5f, deskTop - 24.0f * scale,
                    15.0f * scale, {214, 190, 152, 225}, 0.8f);

    for (int i = 0; i < count; i++) {
        float x = startX + i * (cardW + gap);
        float y = deskTop + (i % 2 == 0 ? 4.0f : 12.0f) * scale;
        Rectangle rec = {x, y, cardW, cardH};
        bool hover = CheckCollisionPointRec(mouse, rec);

        // Lift hovered card slightly toward the camera
        Rectangle drawRec = rec;
        if (hover) drawRec.y -= 10.0f * scale;

        DrawRectangleRounded({drawRec.x + 4, drawRec.y + 5, drawRec.width, drawRec.height},
                             0.06f, 4, {0, 0, 0, 115});

        if (a.paper.id > 0) {
            Color tint = hover ? Color{255, 248, 228, 255} : Color{226, 210, 182, 255};
            DrawTexturePro(a.paper, {0, 0, (float)a.paper.width, (float)a.paper.height},
                           drawRec, {0, 0}, 0.0f, tint);
        } else {
            DrawRectangleRec(drawRec, hover ? Color{240, 224, 190, 255} : Color{216, 198, 165, 255});
        }

        if (hover) {
            DrawRectangleLinesEx(drawRec, 2.2f, {235, 195, 120, 240});
        }

        // Mini heading on the paper
        float pad = 8.0f * scale;
        string tag = "L" + to_string(papers[i].level);
        DrawTextEx(a.sansFont.font, tag.c_str(), {drawRec.x + pad, drawRec.y + pad * 0.8f},
                   11.5f * scale, 0.5f, {120, 58, 36, 235});

        drawWrappedText(a.serifFont.font, papers[i].title,
                        {drawRec.x + pad, drawRec.y + 24.0f * scale, drawRec.width - pad * 2.0f, drawRec.height - 32.0f},
                        13.0f * scale, 15.0f * scale, {42, 28, 18, 255}, 0.5f);

        // Decorative fake ink lines below the title
        for (int ln = 0; ln < 4; ln++) {
            float ly = drawRec.y + drawRec.height * 0.56f + ln * 10.0f * scale;
            if (ly < drawRec.y + drawRec.height - 12.0f * scale) {
                DrawLineEx({drawRec.x + pad, ly},
                           {drawRec.x + drawRec.width - pad * (ln == 3 ? 2.4f : 1.1f), ly},
                           1.4f, {85, 62, 42, 110});
            }
        }

        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            clicked = i;
        }
    }

    // Folder tab on the left corner to toggle previous levels' notes
    if (hasArchive) {
        Rectangle tab = {22.0f * scale, deskTop + 26.0f * scale, 148.0f * scale, 48.0f * scale};
        bool hover = CheckCollisionPointRec(mouse, tab);
        Color bg = showArchive ? Color{108, 72, 42, 235} : (hover ? Color{72, 48, 32, 235} : Color{44, 30, 22, 220});
        DrawRectangleRounded(tab, 0.14f, 6, bg);
        DrawRectangleLinesEx(tab, 1.8f, {195, 160, 110, 220});
        drawCenteredStr(a.sansFont.font, showArchive ? "CURRENT LEVEL" : "PAST NOTES",
                        tab.x + tab.width * 0.5f, tab.y + 14.0f * scale,
                        14.5f * scale, {242, 224, 190, 255}, 0.8f);
        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && outToggleArchive) {
            *outToggleArchive = true;
        }
    }

    return clicked;
}

// Draws the clicked note expanded to fill most of the screen.
// Returns true if the player wants to close it.
static bool drawExpandedPaper(const ConfessorAssets& a, const LoreNote& note,
                              int w, int h, float scale, Vector2 mouse) {
    DrawRectangle(0, 0, w, h, {0, 0, 0, 198});

    float ph = h * 0.84f;
    float pw = ph * 0.74f;
    if (pw > w * 0.78f) {
        pw = w * 0.78f;
        ph = pw / 0.74f;
    }
    Rectangle sheet = {(w - pw) * 0.5f, (h - ph) * 0.5f, pw, ph};

    if (a.paper.id > 0) {
        DrawTexturePro(a.paper, {0, 0, (float)a.paper.width, (float)a.paper.height},
                       sheet, {0, 0}, 0.0f, WHITE);
    } else {
        DrawRectangleRec(sheet, {236, 220, 186, 255});
    }

    float padX = pw * 0.11f;
    float padY = ph * 0.09f;

    string chapterTag = TextFormat("LEVEL %d  *  %s", note.level, note.headerLine);
    DrawTextEx(a.sansFont.font, chapterTag.c_str(),
               {sheet.x + padX, sheet.y + padY}, 18.0f * scale, 1.0f, {128, 56, 36, 235});

    float titleY = sheet.y + padY + 34.0f * scale;
    DrawTextEx(a.serifFont.font, note.title,
               {sheet.x + padX, titleY}, 34.0f * scale, 1.0f, {36, 22, 14, 255});

    DrawLineEx({sheet.x + padX, titleY + 46.0f * scale},
               {sheet.x + pw - padX, titleY + 46.0f * scale},
               2.0f, {110, 76, 50, 175});

    Rectangle bodyBox = {
        sheet.x + padX,
        titleY + 72.0f * scale,
        pw - padX * 2.0f,
        ph - padY * 2.0f - 135.0f * scale
    };
    drawWrappedText(a.serifFont.font, note.body, bodyBox,
                    24.0f * scale, 36.0f * scale, {44, 28, 18, 255}, 0.7f);

    drawCenteredStr(a.sansFont.font, "Click outside or press ESC to place note back on desk",
                    w * 0.5f, sheet.y + ph - padY * 0.65f, 15.0f * scale, {95, 68, 44, 225}, 0.6f);

    // Close button in top-right corner of the sheet
    Rectangle closeBtn = {sheet.x + pw - 50.0f * scale, sheet.y + 18.0f * scale, 32.0f * scale, 32.0f * scale};
    bool closeHover = CheckCollisionPointRec(mouse, closeBtn);
    DrawRectangleRounded(closeBtn, 0.25f, 4, closeHover ? Color{145, 38, 38, 240} : Color{82, 52, 36, 200});
    drawCenteredStr(a.sansFont.font, "X", closeBtn.x + closeBtn.width * 0.5f,
                    closeBtn.y + 6.0f * scale, 18.0f * scale, {248, 236, 215, 255}, 0.5f);

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
        return true;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (closeHover || !CheckCollisionPointRec(mouse, sheet)) {
            return true;
        }
    }
    return false;
}

// =============================================================================
// Question box & "ARE YOU SURE?" dialog
// =============================================================================

// Draws a semi-transparent interrogation card with 4 clickable options.
// Returns the clicked option index (0..3), or -1 if none.
static int drawQuestionPanel(const ConfessorAssets& a, const ConfessorQuestion& q,
                             bool isSinPrompt, int w, int h, float scale, Vector2 mouse,
                             int questionNum, int totalQuestions, int shownChars,
                             bool highlightCorrect = false) {
    float panelW = w * 0.68f;
    float panelX = (w - panelW) * 0.5f;
    float panelY = h * 0.42f;
    float panelH = h * 0.305f;

    Color bg = isSinPrompt ? Color{28, 10, 12, 224} : Color{14, 11, 10, 218};
    Color border = isSinPrompt ? Color{196, 62, 58, 235} : Color{168, 130, 86, 220};

    // Dialogue & question boxes use sharp Undertale/Omori pixel frames
    drawPixelBox({panelX, panelY, panelW, panelH}, bg, border, 3.0f);

    string stepLabel = isSinPrompt
        ? "FINAL CONFESSION"
        : TextFormat("QUESTION %d OF %d", questionNum, totalQuestions);
    DrawTextEx(a.sansFont.font, stepLabel.c_str(),
               {panelX + 20.0f * scale, panelY + 12.0f * scale},
               14.0f * scale, 1.3f, isSinPrompt ? Color{240, 115, 105, 255} : Color{214, 178, 122, 255});

    string fullPrompt = q.prompt;
    int clamped = shownChars < (int)fullPrompt.size() ? shownChars : (int)fullPrompt.size();
    string visiblePrompt = fullPrompt.substr(0, clamped);

    drawWrappedText(a.serifFont.font, visiblePrompt,
                    {panelX + 20.0f * scale, panelY + 34.0f * scale, panelW - 40.0f * scale, 60.0f * scale},
                    19.5f * scale, 24.0f * scale, {244, 232, 212, 255}, 0.6f);

    int picked = -1;
    float optStartY = panelY + 84.0f * scale;
    float optH = (panelH - 96.0f * scale) / 4.0f - 4.0f * scale;
    if (optH < 26.0f * scale) optH = 26.0f * scale;

    for (int i = 0; i < 4; i++) {
        Rectangle rec = {panelX + 20.0f * scale, optStartY + i * (optH + 5.0f * scale), panelW - 40.0f * scale, optH};
        bool hover = CheckCollisionPointRec(mouse, rec);
        bool isDbgAnswer = highlightCorrect && (i == q.correctIndex);

        Color optBg = hover
            ? (isSinPrompt ? Color{96, 28, 30, 240} : Color{68, 52, 34, 240})
            : (isDbgAnswer ? Color{20, 56, 36, 232} : Color{28, 22, 20, 215});
        Color optBorder = isDbgAnswer
            ? Color{110, 245, 165, 250}
            : (hover ? Color{240, 202, 138, 245} : Color{110, 88, 66, 175});

        DrawRectangleRec(rec, optBg);
        DrawRectangleLinesEx(rec, 2.0f, optBorder);

        string line = TextFormat("%c)  %s", 'A' + i, q.options[i]);
        drawWrappedText(a.sansFont.font, line,
                        {rec.x + 12.0f * scale, rec.y + (optH - 16.0f * scale) * 0.5f, rec.width - 24.0f * scale, optH},
                        15.0f * scale, 18.0f * scale, hover ? WHITE : Color{226, 214, 196, 255}, 0.5f);

        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            picked = i;
        }
    }

    return picked;
}

// Draws the "ARE YOU SURE?" overlay. Returns: 1 = confirm, -1 = cancel, 0 = still deciding.
static int drawConfirmDialog(const ConfessorAssets& a, const char* chosenText,
                             bool isSinPrompt, int w, int h, float scale, Vector2 mouse) {
    DrawRectangle(0, 0, w, h, {0, 0, 0, 170});

    float boxW = w * 0.52f;
    float boxH = 235.0f * scale;
    Rectangle box = {(w - boxW) * 0.5f, (h - boxH) * 0.5f, boxW, boxH};

    drawPixelBox(box, {12, 8, 10, 250},
                 isSinPrompt ? Color{220, 72, 66, 245} : Color{226, 200, 152, 245}, 3.0f);

    drawCenteredStr(a.serifFont.font, "ARE YOU SURE?", box.x + box.width * 0.5f,
                    box.y + 24.0f * scale, 30.0f * scale, {245, 226, 192, 255}, 1.5f);

    drawWrappedText(a.sansFont.font, string("\"") + chosenText + "\"",
                    {box.x + 28.0f * scale, box.y + 74.0f * scale, box.width - 56.0f * scale, 72.0f * scale},
                    17.5f * scale, 22.0f * scale, {226, 206, 178, 245}, 0.5f);

    float btnW = 165.0f * scale;
    float btnH = 44.0f * scale;
    float btnY = box.y + box.height - btnH - 24.0f * scale;
    Rectangle yesBtn = {box.x + box.width * 0.5f - btnW - 14.0f * scale, btnY, btnW, btnH};
    Rectangle noBtn = {box.x + box.width * 0.5f + 14.0f * scale, btnY, btnW, btnH};

    bool yesHover = CheckCollisionPointRec(mouse, yesBtn);
    bool noHover = CheckCollisionPointRec(mouse, noBtn);

    DrawRectangleRec(yesBtn, yesHover ? Color{138, 42, 38, 250} : Color{92, 28, 28, 240});
    DrawRectangleLinesEx(yesBtn, 2.0f, {236, 192, 140, 240});
    drawCenteredStr(a.sansFont.font, "YES, SWEAR IT", yesBtn.x + btnW * 0.5f,
                    yesBtn.y + 13.0f * scale, 16.0f * scale, WHITE, 0.9f);

    DrawRectangleRec(noBtn, noHover ? Color{70, 60, 52, 245} : Color{42, 36, 32, 235});
    DrawRectangleLinesEx(noBtn, 2.0f, {170, 148, 122, 220});
    drawCenteredStr(a.sansFont.font, "GO BACK", noBtn.x + btnW * 0.5f,
                    noBtn.y + 13.0f * scale, 16.0f * scale, {232, 220, 200, 255}, 0.9f);

    if (IsKeyPressed(KEY_ENTER) || (yesHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) return 1;
    if (IsKeyPressed(KEY_ESCAPE) || (noHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) return -1;
    return 0;
}

// Draws a simple dialogue box at the middle-bottom of the screen (used for Intro & Outro).
static bool drawSpeechPanel(const ConfessorAssets& a, const char* speaker, const string& text,
                            const char* prompt, int w, int h, float scale, Color borderCol) {
    float panelW = w * 0.66f;
    float panelH = 152.0f * scale;
    float panelX = (w - panelW) * 0.5f;
    float panelY = h * 0.52f;

    drawPixelBox({panelX, panelY, panelW, panelH}, {8, 8, 10, 238}, borderCol, 3.0f);

    DrawTextEx(a.sansFont.font, speaker,
               {panelX + 22.0f * scale, panelY + 14.0f * scale},
               15.0f * scale, 1.4f, {222, 184, 128, 255});

    drawWrappedText(a.serifFont.font, text,
                    {panelX + 22.0f * scale, panelY + 42.0f * scale, panelW - 44.0f * scale, 70.0f * scale},
                    20.5f * scale, 26.0f * scale, {244, 234, 216, 255}, 0.6f);

    drawCenteredStr(a.sansFont.font, prompt, w * 0.5f, panelY + panelH - 30.0f * scale,
                    15.0f * scale, {214, 190, 146, 235}, 1.0f);

    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// =============================================================================
// Public entry point 0: RunConfessorPrologue (opening confrontation on New Game)
// =============================================================================

bool RunConfessorPrologue() {
    ConfessorAssets a = loadConfessorAssets();
    ConfessorDialogues dlg = LoadConfessorDialogues();

    // All prologue lines & replies come straight from data/dialogues.json
    const char* lines[6];
    for (int i = 0; i < 6; i++) {
        lines[i] = dlg.prologueLines[i].c_str();
    }

    int step = 0;
    bool waitingForReply = false;
    bool castingFade = false;
    float fadeTimer = 0.0f;
    float timeSec = 0.0f;
    float typeTimer = 0.0f;
    int shownChars = 0;
    bool skipped = false;

    playSfx(a.tapeClick);

    while (!WindowShouldClose() && !skipped) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;
        timeSec += dt;
        if (a.hasDrone) UpdateMusicStream(a.drone);

        // Allow skipping the prologue anytime with TAB or ESC
        if (!castingFade && (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_ESCAPE))) {
            playSfx(a.tapeStop);
            skipped = true;
            break;
        }

        int w = GetRenderWidth();
        int h = GetRenderHeight();
        float scale = h / 760.0f;
        if (scale < 0.80f) scale = 0.80f;
        Vector2 mouse = getMouseRenderPos(w, h);

        int fullLen = (int)string(lines[step]).size();
        if (!castingFade && shownChars < fullLen) {
            typeTimer += dt;
            if (typeTimer >= 0.022f) {
                typeTimer = 0.0f;
                shownChars++;
                if (shownChars % 3 == 0) playSfx(a.typeTick);
            }
        }

        BeginDrawing();

        float tension = (step >= 3) ? 0.65f : 0.25f;
        drawConfessorRoom(a, w, h, timeSec, tension, castingFade ? fadeTimer * 4.0f : 0.0f,
                          !castingFade, "PROLOGUE - THE RECKONING");

        // Small skip hint in the bottom-right corner
        if (!castingFade) {
            drawCenteredStr(a.sansFont.font, "[TAB / ESC]  SKIP",
                            w - 110.0f * scale, h - 34.0f * scale,
                            14.0f * scale, {195, 178, 152, 200}, 0.9f);
        }

        if (castingFade) {
            fadeTimer += dt;
            float alpha = fadeTimer / 1.35f;
            if (alpha > 1.0f) alpha = 1.0f;
            DrawRectangle(0, 0, w, h, {0, 0, 0, (unsigned char)(alpha * 255.0f)});
            drawCenteredStr(a.serifFont.font, "DESCEND.", w * 0.5f, h * 0.45f,
                            46.0f * scale, {225, 195, 145, (unsigned char)((1.0f - alpha * 0.4f) * 255.0f)}, 3.0f);
            if (fadeTimer >= 1.45f) {
                EndDrawing();
                break;
            }
        } else if (waitingForReply) {
            // Brief player reply right after "Can you recall your sins?"
            float panelW = w * 0.58f;
            float panelH = 190.0f * scale;
            float px = (w - panelW) * 0.5f;
            float py = h * 0.50f;
            drawPixelBox({px, py, panelW, panelH}, {8, 8, 10, 244}, {210, 178, 128, 240}, 3.0f);

            drawCenteredStr(a.serifFont.font, lines[3], w * 0.5f, py + 22.0f * scale,
                            24.0f * scale, {244, 232, 212, 255}, 1.0f);

            const char* replies[2] = {
                dlg.prologueReplies[0].c_str(),
                dlg.prologueReplies[1].c_str()
            };
            for (int i = 0; i < 2; i++) {
                Rectangle btn = {px + 34.0f * scale, py + (78.0f + i * 50.0f) * scale,
                                 panelW - 68.0f * scale, 40.0f * scale};
                bool hov = CheckCollisionPointRec(mouse, btn);
                DrawRectangleRec(btn, hov ? Color{82, 54, 36, 245} : Color{32, 24, 20, 225});
                DrawRectangleLinesEx(btn, 2.0f, hov ? Color{240, 204, 142, 245} : Color{125, 98, 72, 190});
                drawCenteredStr(a.sansFont.font, replies[i], btn.x + btn.width * 0.5f,
                                btn.y + 11.0f * scale, 16.5f * scale, hov ? WHITE : Color{226, 214, 196, 255}, 0.8f);
                if (hov && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    waitingForReply = false;
                    step = 4;
                    shownChars = 0;
                    playSfx(a.tapeClick);
                }
            }
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_TWO)) {
                waitingForReply = false;
                step = 4;
                shownChars = 0;
                playSfx(a.tapeClick);
            }
        } else {
            string vis = string(lines[step]).substr(0, shownChars < fullLen ? shownChars : fullLen);
            const char* prompt = (step == 5)
                ? "[ENTER / CLICK]  ENTER THE DUNGEON"
                : "[ENTER / CLICK]  CONTINUE";
            if (drawSpeechPanel(a, "THE CONFESSOR", vis, prompt, w, h, scale, {168, 130, 86, 220})) {
                if (shownChars < fullLen) {
                    shownChars = fullLen;
                } else if (step == 3) {
                    waitingForReply = true;
                } else if (step == 5) {
                    castingFade = true;
                    fadeTimer = 0.0f;
                    playSfx(a.bellToll);
                    playSfx(a.tapeStop);
                } else {
                    step++;
                    shownChars = 0;
                    playSfx(a.tapeClick);
                }
            }
        }

    // Smooth fade-in on entering the Prologue
    float introFade = 0.0f;
    if (timeSec < 0.55f) introFade = 1.0f - (timeSec / 0.55f);
    drawFadeOverlay(w, h, introFade);
    EndDrawing();
    }

    bool ok = !WindowShouldClose();
    unloadConfessorAssets(a);
    return ok;
}

// =============================================================================
// Public entry point 1: RunConfessorSection
// =============================================================================

enum class ConfessorPhase {
    ARRIVAL,
    INTRO,
    QUESTION,
    CONFIRM,
    CORRECT_BEAT,
    VERDICT_SUSPENSE,
    VERDICT_REVEAL,
    OUTRO_CORRECT,
    OUTRO_FAIL
};

ConfessorOutcome RunConfessorSection(int level, const NotesSaveData& notesData) {
    const LevelConfession& chapter = GetLevelConfession(level);
    ConfessorDialogues dlg = LoadConfessorDialogues();
    const LevelDialogue& levelDlg = dlg.levels[(level >= 1 && level <= 10) ? (level - 1) : 0];
    ConfessorAssets a = loadConfessorAssets();

    ConfessorPhase phase = ConfessorPhase::ARRIVAL;
    int qIndex = 0; // 0..seqQuestionCount-1 are sequence Qs, seqQuestionCount is Sin Q
    int pendingOption = -1;
    bool verdictPassed = false;
    bool showArchive = false;
    bool hasExpandedNote = false;
    LoreNote expandedNote{};

    float phaseTimer = 0.0f;
    float timeSec = 0.0f;
    float typeTimer = 0.0f;
    int shownChars = 0;
    float heartbeatTimer = 2.4f;
    float wrongShake = 0.0f;

    bool hasArchiveNotes = false;
    for (const string& id : notesData.collectedNoteIds) {
        const LoreNote* n = FindLoreNoteById(id);
        if (n && n->level < level) {
            hasArchiveNotes = true;
            break;
        }
    }

    playSfx(a.tapeClick);

    ConfessorOutcome outcome = ConfessorOutcome::PASSED;
    ConfessorDebugState dbg{};
    bool done = false;

    while (!WindowShouldClose() && !done) {
        if (IsDebugTogglePressed()) {
            dbg.enabled = !dbg.enabled;
        }
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;
        timeSec += dt;
        phaseTimer += dt;
        if (wrongShake > 0.0f) {
            wrongShake -= dt * 1.4f;
            if (wrongShake < 0.0f) wrongShake = 0.0f;
        }
        if (a.hasDrone) UpdateMusicStream(a.drone);

        int w = GetRenderWidth();
        int h = GetRenderHeight();
        float scale = h / 760.0f;
        if (scale < 0.80f) scale = 0.80f;
        Vector2 mouse = getMouseRenderPos(w, h);

        bool isSinPrompt = (qIndex >= chapter.seqQuestionCount);
        const ConfessorQuestion& currentQ = isSinPrompt
            ? chapter.sinQuestion
            : chapter.seqQuestions[qIndex];
        float tension = isSinPrompt ? 0.82f : (0.25f + 0.15f * qIndex);
        if (phase == ConfessorPhase::VERDICT_SUSPENSE) tension = 0.95f;
        if (phase == ConfessorPhase::VERDICT_REVEAL && !verdictPassed) tension = 1.0f;
        if (phase == ConfessorPhase::OUTRO_FAIL) tension = 1.0f;

        // Subtle heartbeat pulse during the final sin confession & verdict suspense
        if ((isSinPrompt && phase != ConfessorPhase::OUTRO_CORRECT && phase != ConfessorPhase::OUTRO_FAIL)
            || phase == ConfessorPhase::VERDICT_SUSPENSE) {
            heartbeatTimer -= dt;
            if (heartbeatTimer <= 0.0f) {
                playSfx(a.heartbeat);
                heartbeatTimer = (phase == ConfessorPhase::VERDICT_SUSPENSE) ? 0.85f : 1.55f;
            }
        }

        // Typewriter reveal for the active dialogue line (all fetched from data/dialogues.json!)
        string activeStr;
        if (phase == ConfessorPhase::ARRIVAL) activeStr = levelDlg.arrival;
        else if (phase == ConfessorPhase::INTRO) {
            activeStr = (level == 1)
                ? (levelDlg.intro + " " + dlg.deskHintLevel1)
                : levelDlg.intro;
        } else if (phase == ConfessorPhase::OUTRO_CORRECT) {
            activeStr = levelDlg.passOutro;
        } else if (phase == ConfessorPhase::OUTRO_FAIL) {
            activeStr = levelDlg.failOutro;
        } else {
            activeStr = currentQ.prompt;
        }
        int fullLen = (int)activeStr.size();
        if (shownChars < fullLen) {
            typeTimer += dt;
            if (typeTimer >= 0.022f) {
                typeTimer = 0.0f;
                shownChars++;
                if (shownChars % 3 == 0 && phase != ConfessorPhase::VERDICT_REVEAL) {
                    playSfx(a.typeTick);
                }
            }
        }

        BeginDrawing();

        bool reelsSpinning = (phase != ConfessorPhase::OUTRO_FAIL &&
                              !(phase == ConfessorPhase::VERDICT_REVEAL && !verdictPassed));
        drawConfessorRoom(a, w, h, timeSec, tension, wrongShake, reelsSpinning, chapter.chapterTitle);

        vector<LoreNote> deskPapers = dbg.unlockAllNotes
            ? (showArchive ? GetAllLoreNotes() : GetNotesForLevel(level))
            : getNotesByArchiveFilter(notesData, level, showArchive);

        if (hasExpandedNote) {
            if (drawExpandedPaper(a, expandedNote, w, h, scale, mouse)) {
                hasExpandedNote = false;
                playSfx(a.paperPut);
            }
        } else if (phase == ConfessorPhase::ARRIVAL) {
            string vis = activeStr.substr(0, shownChars < fullLen ? shownChars : fullLen);
            if (phaseTimer > 0.25f &&
                drawSpeechPanel(a, "THE CONFESSOR", vis, "[ENTER / CLICK]  CONTINUE",
                                w, h, scale, {168, 130, 86, 220})) {
                if (shownChars < fullLen) {
                    shownChars = fullLen;
                } else {
                    phase = ConfessorPhase::INTRO;
                    phaseTimer = 0.0f;
                    shownChars = 0;
                    playSfx(a.tapeClick);
                }
            }
        } else if (phase == ConfessorPhase::INTRO) {
            bool toggle = false;
            int clickedPaper = drawDeskPapers(a, deskPapers, w, h, scale, mouse,
                                              showArchive, hasArchiveNotes, &toggle);
            if (toggle) {
                showArchive = !showArchive;
                playSfx(a.paperPick);
            } else if (clickedPaper >= 0) {
                expandedNote = deskPapers[clickedPaper];
                hasExpandedNote = true;
                playSfx(a.paperPick);
            } else {
                string vis = activeStr.substr(0, shownChars < fullLen ? shownChars : fullLen);
                if (phaseTimer > 0.25f &&
                    drawSpeechPanel(a, "THE CONFESSOR", vis, "[ENTER / CLICK]  BEGIN",
                                    w, h, scale, {168, 130, 86, 220})) {
                    if (shownChars < fullLen) {
                        shownChars = fullLen;
                    } else {
                        phase = ConfessorPhase::QUESTION;
                        phaseTimer = 0.0f;
                        shownChars = 0;
                        playSfx(a.tapeClick);
                    }
                }
            }
        } else if (phase == ConfessorPhase::QUESTION) {
            bool toggle = false;
            int clickedPaper = drawDeskPapers(a, deskPapers, w, h, scale, mouse,
                                              showArchive, hasArchiveNotes, &toggle);
            if (toggle) {
                showArchive = !showArchive;
                playSfx(a.paperPick);
            } else if (clickedPaper >= 0) {
                expandedNote = deskPapers[clickedPaper];
                hasExpandedNote = true;
                playSfx(a.paperPick);
            } else {
                int picked = drawQuestionPanel(a, currentQ, isSinPrompt, w, h, scale, mouse,
                                               qIndex + 1, chapter.seqQuestionCount, shownChars,
                                               dbg.enabled && dbg.highlightCorrect);
                if (picked >= 0) {
                    pendingOption = picked;
                    phase = ConfessorPhase::CONFIRM;
                    phaseTimer = 0.0f;
                    playSfx(a.tapeClick);
                }
            }
        } else if (phase == ConfessorPhase::CONFIRM) {
            // Keep the question lightly visible behind the confirm box
            drawQuestionPanel(a, currentQ, isSinPrompt, w, h, scale, {-100, -100},
                              qIndex + 1, chapter.seqQuestionCount, fullLen);
            int choice = drawConfirmDialog(a, currentQ.options[pendingOption],
                                           isSinPrompt, w, h, scale, mouse);
            if (choice == -1) {
                pendingOption = -1;
                phase = ConfessorPhase::QUESTION;
                playSfx(a.tapeClick);
            } else if (choice == 1) {
                playSfx(a.stampConfirm);
                bool right = (pendingOption == currentQ.correctIndex);
                if (isSinPrompt || !right) {
                    // Build suspense before delivering the dramatic verdict!
                    verdictPassed = right;
                    phase = ConfessorPhase::VERDICT_SUSPENSE;
                    phaseTimer = 0.0f;
                    heartbeatTimer = 0.1f;
                } else {
                    phase = ConfessorPhase::CORRECT_BEAT;
                    phaseTimer = 0.0f;
                }
            }
        } else if (phase == ConfessorPhase::CORRECT_BEAT) {
            drawSpeechPanel(a, "THE CONFESSOR", "...Noted. Continue.",
                            "", w, h, scale, {120, 210, 165, 235});
            if (phaseTimer >= 1.0f) {
                qIndex++;
                pendingOption = -1;
                phase = ConfessorPhase::QUESTION;
                phaseTimer = 0.0f;
                shownChars = 0;
                playSfx(a.tapeClick);
            }
        } else if (phase == ConfessorPhase::VERDICT_SUSPENSE) {
            DrawRectangle(0, 0, w, h, {0, 0, 0, 120});
            int dots = ((int)(phaseTimer * 2.5f)) % 4;
            string line = dlg.verdictIntro.substr(0, dlg.verdictIntro.size() >= 3 ? dlg.verdictIntro.size() - 3 : dlg.verdictIntro.size());
            for (int d = 0; d < dots; d++) line.push_back('.');
            drawCenteredStr(a.serifFont.font, line.c_str(), w * 0.5f, h * 0.48f,
                            34.0f * scale, {236, 222, 198, 255}, 1.8f);
            if (phaseTimer >= 1.75f) {
                phase = ConfessorPhase::VERDICT_REVEAL;
                phaseTimer = 0.0f;
                if (verdictPassed) {
                    playSfx(a.bellToll);
                } else {
                    wrongShake = 1.0f;
                    playSfx(a.wrongGavel);
                    playSfx(a.tapeStop);
                }
            }
        } else if (phase == ConfessorPhase::VERDICT_REVEAL) {
            const char* word = (level >= 10)
                ? (verdictPassed ? dlg.verdictFinalTrue.c_str() : dlg.verdictFinalFalse.c_str())
                : (verdictPassed ? dlg.verdictTrue.c_str() : dlg.verdictFalse.c_str());
            Color tint = verdictPassed ? Color{150, 245, 190, 255} : Color{240, 72, 72, 255};
            Color flash = verdictPassed ? Color{110, 220, 175, 0} : Color{160, 16, 20, 0};
            float fa = 1.0f - (phaseTimer / 1.45f);
            if (fa < 0.0f) fa = 0.0f;
            flash.a = (unsigned char)((verdictPassed ? 65 : 145) * fa);
            DrawRectangle(0, 0, w, h, flash);

            drawCenteredStr(a.sansFont.font, dlg.verdictIntro.c_str(), w * 0.5f, h * 0.39f,
                            20.0f * scale, {220, 205, 185, 225}, 1.4f);
            drawCenteredStr(a.serifFont.font, word, w * 0.5f, h * 0.46f,
                            72.0f * scale, tint, 4.0f);
            if (phaseTimer >= 1.55f) {
                phase = verdictPassed ? ConfessorPhase::OUTRO_CORRECT : ConfessorPhase::OUTRO_FAIL;
                phaseTimer = 0.0f;
                shownChars = 0;
            }
        } else if (phase == ConfessorPhase::OUTRO_CORRECT) {
            string vis = activeStr.substr(0, shownChars < fullLen ? shownChars : fullLen);
            const char* cont = (level >= 10)
                ? "[ENTER / CLICK]  STEP INTO THE MORNING"
                : "[ENTER / CLICK]  DESCEND";
            if (phaseTimer > 0.35f &&
                drawSpeechPanel(a, "THE CONFESSOR", vis, cont,
                                w, h, scale, {135, 225, 175, 240})) {
                if (shownChars < fullLen) {
                    shownChars = fullLen;
                } else {
                    outcome = ConfessorOutcome::PASSED;
                    done = true;
                }
            }
        } else if (phase == ConfessorPhase::OUTRO_FAIL) {
            string vis = activeStr.substr(0, shownChars < fullLen ? shownChars : fullLen);
            if (phaseTimer > 0.35f &&
                drawSpeechPanel(a, "THE CONFESSOR", vis, "[ENTER / CLICK]  TO THE DUNGEON",
                                w, h, scale, {215, 72, 68, 240})) {
                if (shownChars < fullLen) {
                    shownChars = fullLen;
                } else {
                    outcome = ConfessorOutcome::FAILED_NEED_PENALTY;
                    done = true;
                }
            }
        }

        // Unified Ctrl+Q / F1 Confessor debug overlay
        const char* pName = (phase == ConfessorPhase::ARRIVAL) ? "ARRIVAL"
                          : (phase == ConfessorPhase::INTRO) ? "INTRO"
                          : (phase == ConfessorPhase::QUESTION) ? "QUESTION"
                          : (phase == ConfessorPhase::CONFIRM) ? "CONFIRM"
                          : (phase == ConfessorPhase::CORRECT_BEAT) ? "CORRECT"
                          : (phase == ConfessorPhase::VERDICT_SUSPENSE) ? "VERDICT..."
                          : (phase == ConfessorPhase::VERDICT_REVEAL) ? "VERDICT"
                          : (phase == ConfessorPhase::OUTRO_CORRECT) ? "OUTRO OK"
                          : "OUTRO FAIL";
        ConfessorDebugActions dbgAct = DrawConfessorDebugPanel(
            dbg, level, pName, qIndex + 1, chapter.seqQuestionCount,
            isSinPrompt, currentQ.correctIndex, a.sansFont.font, h, mouse
        );
        if (dbgAct.instantPass) {
            playSfx(a.bellToll);
            outcome = ConfessorOutcome::PASSED;
            done = true;
        } else if (dbgAct.triggerPenalty) {
            playSfx(a.wrongGavel);
            outcome = ConfessorOutcome::FAILED_NEED_PENALTY;
            done = true;
        } else if (dbgAct.pickCorrect) {
            if (isSinPrompt) {
                phase = ConfessorPhase::OUTRO_CORRECT;
                phaseTimer = 0.0f;
                shownChars = 0;
                playSfx(a.bellToll);
            } else {
                qIndex++;
                pendingOption = -1;
                phase = ConfessorPhase::QUESTION;
                phaseTimer = 0.0f;
                shownChars = 0;
                playSfx(a.stampConfirm);
            }
        }

    // Smooth fade-in on entering the Confessor sequence
    float introFade = 0.0f;
    if (timeSec < 0.55f) introFade = 1.0f - (timeSec / 0.55f);
    drawFadeOverlay(w, h, introFade);
    EndDrawing();
    }

    if (WindowShouldClose()) outcome = ConfessorOutcome::WINDOW_CLOSED;
    unloadConfessorAssets(a);
    return outcome;
}

// =============================================================================
// Public entry point 2: RunRevelationScreen (shown after surviving the penalty)
// =============================================================================

bool RunRevelationScreen(int level, const NotesSaveData& notesData) {
    const LevelConfession& chapter = GetLevelConfession(level);
    ConfessorDialogues dlg = LoadConfessorDialogues();
    const LevelDialogue& levelDlg = dlg.levels[(level >= 1 && level <= 10) ? (level - 1) : 0];
    ConfessorAssets a = loadConfessorAssets();

    bool showArchive = false;
    bool hasExpandedNote = false;
    LoreNote expandedNote{};
    bool hasArchiveNotes = false;
    for (const string& id : notesData.collectedNoteIds) {
        const LoreNote* n = FindLoreNoteById(id);
        if (n && n->level < level) {
            hasArchiveNotes = true;
            break;
        }
    }

    // 3-beat post-penalty dialogue:
    //   0 = revelation_intro
    //   1 = revelation_line (truth revealed aloud + true sin callout)
    //   2 = pass_outro (smooth lead-in to next level or ending)
    int beat = 0;
    float timeSec = 0.0f;
    float beatTimer = 0.0f;
    float typeTimer = 0.0f;
    int shownChars = 0;
    playSfx(a.bellToll);

    bool done = false;
    while (!WindowShouldClose() && !done) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;
        timeSec += dt;
        beatTimer += dt;
        if (a.hasDrone) UpdateMusicStream(a.drone);

        int w = GetRenderWidth();
        int h = GetRenderHeight();
        float scale = h / 760.0f;
        if (scale < 0.80f) scale = 0.80f;
        Vector2 mouse = getMouseRenderPos(w, h);

        // Pick the active Confessor line from data/dialogues.json
        string activeStr;
        if (beat == 0) activeStr = dlg.revelationIntro;
        else if (beat == 1) activeStr = levelDlg.revelationLine;
        else activeStr = levelDlg.passOutro;

        int fullLen = (int)activeStr.size();
        if (shownChars < fullLen) {
            typeTimer += dt;
            if (typeTimer >= 0.022f) {
                typeTimer = 0.0f;
                shownChars++;
                if (shownChars % 3 == 0) playSfx(a.typeTick);
            }
        }

        BeginDrawing();
        drawConfessorRoom(a, w, h, timeSec, (beat == 1) ? 0.35f : 0.2f, 0.0f, true, chapter.chapterTitle);

        vector<LoreNote> deskPapers = getNotesByArchiveFilter(notesData, level, showArchive);

        if (hasExpandedNote) {
            if (drawExpandedPaper(a, expandedNote, w, h, scale, mouse)) {
                hasExpandedNote = false;
                playSfx(a.paperPut);
            }
        } else {
            bool toggle = false;
            int clickedPaper = drawDeskPapers(a, deskPapers, w, h, scale, mouse,
                                              showArchive, hasArchiveNotes, &toggle);
            if (toggle) {
                showArchive = !showArchive;
                playSfx(a.paperPick);
            } else if (clickedPaper >= 0) {
                expandedNote = deskPapers[clickedPaper];
                hasExpandedNote = true;
                playSfx(a.paperPick);
            } else {
                string vis = activeStr.substr(0, shownChars < fullLen ? shownChars : fullLen);
                bool advance = false;

                if (beat == 1) {
                    // Taller dialogue box so the Confessor's truth and the TRUE SIN line stay readable
                    float panelW = w * 0.70f;
                    float panelH = 214.0f * scale;
                    float panelX = (w - panelW) * 0.5f;
                    float panelY = h * 0.48f;
                    drawPixelBox({panelX, panelY, panelW, panelH}, {8, 8, 10, 240}, {226, 200, 152, 240}, 3.0f);

                    DrawTextEx(a.sansFont.font, "THE CONFESSOR",
                               {panelX + 22.0f * scale, panelY + 14.0f * scale},
                               15.0f * scale, 1.4f, {222, 184, 128, 255});

                    drawWrappedText(a.serifFont.font, vis,
                                    {panelX + 22.0f * scale, panelY + 42.0f * scale, panelW - 44.0f * scale, 82.0f * scale},
                                    20.0f * scale, 25.0f * scale, {244, 234, 216, 255}, 0.6f);

                    const char* trueSin = chapter.sinQuestion.options[chapter.sinQuestion.correctIndex];
                    string sinLine = string("TRUE SIN: ") + trueSin;
                    DrawLineEx({panelX + 22.0f * scale, panelY + panelH - 80.0f * scale},
                               {panelX + panelW - 22.0f * scale, panelY + panelH - 80.0f * scale},
                               1.5f, {150, 118, 80, 180});
                    drawWrappedText(a.sansFont.font, sinLine,
                                    {panelX + 22.0f * scale, panelY + panelH - 70.0f * scale, panelW - 44.0f * scale, 40.0f * scale},
                                    14.5f * scale, 18.0f * scale, {242, 168, 152, 255}, 0.5f);

                    drawCenteredStr(a.sansFont.font, "[ENTER / CLICK]  CONTINUE", w * 0.5f,
                                    panelY + panelH - 28.0f * scale, 14.5f * scale, {214, 190, 146, 235}, 1.0f);

                    advance = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
                } else {
                    const char* prompt = (beat == 2)
                        ? ((level >= 10) ? "[ENTER / CLICK]  CONTINUE TO ENDING" : "[ENTER / CLICK]  CONTINUE TO NEXT LEVEL")
                        : "[ENTER / CLICK]  CONTINUE";
                    advance = drawSpeechPanel(a, "THE CONFESSOR", vis, prompt,
                                              w, h, scale, {226, 200, 152, 230});
                }

                if (beatTimer > 0.28f && advance) {
                    if (shownChars < fullLen) {
                        shownChars = fullLen;
                    } else if (beat < 2) {
                        beat++;
                        beatTimer = 0.0f;
                        typeTimer = 0.0f;
                        shownChars = 0;
                        playSfx(a.tapeClick);
                    } else {
                        playSfx(a.tapeClick);
                        done = true;
                    }
                }
            }
        }

        // Smooth fade-in on entering the Revelation screen
        float introFade = 0.0f;
        if (timeSec < 0.55f) introFade = 1.0f - (timeSec / 0.55f);
        drawFadeOverlay(w, h, introFade);
        EndDrawing();
    }

    bool ok = !WindowShouldClose();
    unloadConfessorAssets(a);
    return ok;
}
