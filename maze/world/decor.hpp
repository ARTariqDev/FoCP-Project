#pragma once

#include "../core/internal.hpp"

MazeDecor generateMazeDecor(const Maze& maze);
void drawMazeDecor(const MazeDecor& decor, const MazeTextures& textures,
                   const ViewBounds& view, float timeSec);
