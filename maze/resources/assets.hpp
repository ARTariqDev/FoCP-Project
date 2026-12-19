#pragma once

#include "../core/internal.hpp"

MazeTextures loadMazeTextures();
void unloadMazeTextures(MazeTextures& tex);

MazeAudio loadMazeAudio();
void unloadMazeAudio(MazeAudio& audio);

void playFootstep(MazeAudio& audio, int& stepCounter, bool sprinting);
void playMonsterStep(MazeAudio& audio, int& monsterStepCounter,
                     Vector2 monsterPos, Vector2 playerPos, float distTiles);
