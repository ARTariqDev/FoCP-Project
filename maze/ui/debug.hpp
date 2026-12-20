#pragma once

#include "../core/internal.hpp"

struct DebugLayout {
    float pad = 0.0f;
    float innerX = 0.0f;
    float innerW = 0.0f;
    float gridTopY = 0.0f;
    float cellGap = 0.0f;
    float lvlBtnW = 0.0f;
    float lvlBtnH = 0.0f;

    Rectangle panel{};
    Rectangle prevLvlBtn{};
    Rectangle nextLvlBtn{};
    Rectangle speedTrack{};
    Rectangle speedHitbox{};
    Rectangle resetSpeedBtn{};
    Rectangle regenBtn{};
    Rectangle alertBtn{};
    Rectangle timerBtn{};
    Rectangle testRhythmBtn{};
    Rectangle testPenaltyBtn{};
    Rectangle skipLevelBtn{};
};

DebugLayout buildDebugLayout(int viewW, int viewH, float uiScale);
void handleDebugSliderInput(MazeGameState& state, const DebugLayout& layout, Vector2 mousePos);
void drawDebugWorldOverlays(const MazeGameState& state);
void drawDebugSidebar(MazeGameState& state, MazeAudio& audio, const MazeCallbacks& callbacks,
                      const CleanFont& uiFont,
                      const DebugLayout& layout, float uiScale, Vector2 mousePos,
                      void (*onLoadLevel)(MazeGameState&, MazeAudio&, int));
