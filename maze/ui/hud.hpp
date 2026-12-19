#pragma once

#include "../core/internal.hpp"

void drawMazeHud(MazeGameState& state, MazeAudio& audio, const MazeTextures& textures,
                 int viewW, int viewH, float uiScale, Vector2 mousePos, float timeSec);

void drawStatusBanner(const MazeGameState& state, int viewW, int viewH,
                      float uiScale, float debugPanelX);

void drawPauseMenu(MazeGameState& state, MazeAudio& audio, const MazeCallbacks& callbacks,
                   const CleanFont& serif, const CleanFont& sans,
                   int viewW, int viewH, float uiScale, Vector2 mousePos,
                   void (*onRestartLevel)(MazeGameState&, MazeAudio&));
