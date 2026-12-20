#pragma once

#include "../core/internal.hpp"

CollisionResult moveAndCollide(const Maze& maze, Player& player, Vector2 moveDir,
                               float activeSpeed, bool exitUnlocked, float dt);

void updatePlayerMovement(MazeGameState& state, MazeAudio& audio, bool shiftDown, float dt);
void updateStamina(Player& player, MazeAudio& audio, float dt);
void updatePlayerAnimation(Player& player, MazeAudio& audio, int& stepCounter, float dt);
void checkTileInteractions(MazeGameState& state, MazeAudio& audio, const MazeCallbacks& callbacks);
void updateChestRitualPrompt(MazeGameState& state, MazeAudio& audio,
                             const MazeCallbacks& callbacks);
void debugSkipCurrentLevel(MazeGameState& state, MazeAudio& audio,
                           const MazeCallbacks& callbacks);
