#pragma once

#include "../core/internal.hpp"

void drawMazeHud(MazeGameState& state, MazeAudio& audio, const MazeTextures& textures,
                 const CleanFont& uiFont,
                 int viewW, int viewH, float uiScale, Vector2 mousePos, float timeSec);

void drawStatusBanner(const MazeGameState& state, const CleanFont& uiFont,
                      int viewW, int viewH, float uiScale, float debugPanelX);

void drawChestRitualPrompt(const MazeGameState& state, const MazeTextures& textures,
                           const CleanFont& uiFont, int viewW, int viewH, float timeSec);

void drawPauseMenu(MazeGameState& state, MazeAudio& audio, const MazeCallbacks& callbacks,
                   const CleanFont& serif, const CleanFont& sans,
                   int viewW, int viewH, float uiScale, Vector2 mousePos,
                   void (*onRestartLevel)(MazeGameState&, MazeAudio&));
