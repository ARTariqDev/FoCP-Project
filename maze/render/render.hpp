#pragma once

#include "../core/internal.hpp"

void drawMazeTiles(const Maze& maze, const MazeTextures& textures, const ViewBounds& view,
                   bool exitUnlocked, float pulse,
                   GridPos failedChest, float chestCooldown, const CleanFont& uiFont);
void drawActiveLure(const ActiveLure& lure, const MazeTextures& textures,
                    const CleanFont& uiFont, float timeSec);
void drawPlayerSprite(const Player& player, const MazeTextures& textures, float lanternFlicker);
void drawMonsterSprite(const Monster& monster, int level, const MazeTextures& textures);

void drawLanternOverlay(const MazeGameState& state, const MazeTextures& textures,
                        int viewW, int viewH, float uiScale, float timeSec);
void drawJumpscareScreen(const MazeGameState& state, const MazeTextures& textures,
                         int viewW, int viewH, float uiScale);
void drawEndOverlay(const MazeGameState& state, const CleanFont& uiFont,
                    int viewW, int viewH, float uiScale);
