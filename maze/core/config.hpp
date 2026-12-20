#pragma once

#include "raylib.h"

// =============================================================================
// Maze configuration
// Edit these values to tweak gameplay feel, visuals, audio, and text.
// Per-level scaling (maze size, chests, monster speeds) is in levels.hpp.
// =============================================================================

// World and player
const float TILE_SIZE = 64.0f;
const float PLAYER_HALF_W = 19.0f;
const float PLAYER_HALF_H = 19.0f;
const float DEFAULT_WALK_SPEED = 180.0f;
const float SPRINT_MULTIPLIER = 1.65f;
const float CORNER_ASSIST_SPEED = 140.0f;
const float CORNER_MAX_OVERLAP = 18.0f;
const float WALL_BUMP_COOLDOWN = 0.42f;
const float LOCKED_DOOR_COOLDOWN = 0.55f;
const float CHEST_DEFER_COOLDOWN = 3.0f;
const float CHEST_FAIL_COOLDOWN = 12.0f;
const float MONSTER_FAIL_BOOST_DURATION = 15.0f;
const float MONSTER_FAIL_BOOST_MULT = 1.6f;
const float COLLISION_EPSILON = 0.01f;
const float MIN_MOVE_EPSILON = 0.05f;
const float INTERACTION_HALF_SCALE = 0.7f;

// Stamina
const float MAX_STAMINA = 100.0f;
const float STAMINA_DRAIN_RATE = 28.0f;
const float STAMINA_REGEN_IDLE = 24.0f;
const float STAMINA_REGEN_WALK = 16.0f;
const float STAMINA_REGEN_DELAY = 0.45f;
const float EXHAUSTION_RECOVERY = 25.0f;

// Lure, timer, jumpscare
const float LURE_DURATION = 5.0f;
const float LOW_TIME_WARNING_SEC = 15.0f;
const float JUMPSCARE_DURATION = 1.15f;

// Animation & sprite sheets
const int SHEET_COLS = 8;
const int SHEET_ROWS = 3;
const float WALK_FRAME_TIME = 0.072f;
const float RUN_FRAME_TIME = 0.048f;
const float TORCH_FPS = 9.0f;
const int TORCH_FRAMES = 4;

// Sprite draw scales (fraction of TILE_SIZE)
const float CHEST_DRAW_SCALE = 0.80f;
const float LURE_DRAW_SCALE = 0.72f;
const float PLAYER_DRAW_SCALE = 0.84f;
const float MONSTER_DRAW_SCALE = 0.96f;

// Camera
const float VISIBLE_TILES_VERTICAL = 9.5f;
const float ZOOM_STEP = 0.12f;
const float ZOOM_MIN = 0.55f;
const float ZOOM_MAX = 2.2f;
const float CAMERA_MIN_ZOOM = 0.35f;
const float CAMERA_SMOOTHING = 9.0f;
const float MAX_FRAME_DT = 0.05f;
const float UI_REF_HEIGHT = 900.0f;
const float HUD_REF_WIDTH = 1180.0f;
const float HUD_MIN_SCALE_W = 0.65f;

// Lantern darkness
const int LANTERN_TEX_SIZE = 512;
const float LANTERN_CLEAR_RADIUS = 0.24f;
const float LANTERN_FALLOFF_WIDTH = 0.72f;
const float LANTERN_MAX_DARKNESS = 224.0f;
const float LANTERN_OVERLAY_SCALE = 1.45f;
const float DANGER_BORDER_DIST_TILES = 6.0f;

// Monster audio distance & heartbeat
const int STEP_SOUND_COUNT = 3;
const float MONSTER_STEP_HEAR_TILES = 13.5f;
const float MONSTER_PAN_RANGE_TILES = 7.0f;
const float MONSTER_PAN_MAX = 0.85f;
const float HEARTBEAT_DIST_TILES = 7.5f;
const float HEARTBEAT_RANGE_TILES = 8.0f;
const float HEARTBEAT_MIN_VOL = 0.25f;
const float HEARTBEAT_VOL_SCALE = 0.55f;
const float HEARTBEAT_MAX_INTERVAL = 1.05f;
const float HEARTBEAT_MIN_GAP_SCALE = 0.62f;

// Sound volumes (0.0 to 1.0)
const float VOL_WALK_STEP = 0.48f;
const float VOL_RUN_STEP = 0.64f;
const float VOL_MONSTER_STEP = 0.85f;
const float VOL_EXHAUSTED = 0.55f;
const float VOL_WALL_BUMP = 0.45f;
const float VOL_DOOR_LOCKED = 0.72f;
const float VOL_DOOR_UNLOCK = 0.85f;
const float VOL_CHEST_OPEN = 0.75f;
const float VOL_EXIT_ESCAPE = 0.85f;
const float VOL_LURE_ACTIVE = 0.72f;
const float VOL_CHASE_STING = 0.78f;
const float VOL_HEARTBEAT = 0.65f;
const float VOL_JUMPSCARE = 0.92f;
const float VOL_LEVEL_CLEAR = 0.80f;
const float VOL_TIMER_TICK = 0.55f;
const float VOL_AMBIENCE = 0.34f;

// Decor spawn chances & wall spacing
const int TORCH_MIN_SPACING = 5;
const float TORCH_CHANCE = 0.42f;
const float CHAIN_CHANCE = 0.14f;
const float COBWEB_CHANCE = 0.34f;
const float BLOOD_CHANCE_DEAD_END = 0.28f;
const float BLOOD_CHANCE_NORMAL = 0.12f;
const float BONES_CHANCE_DEAD_END = 0.22f;
const float BONES_CHANCE_NORMAL = 0.06f;
const float PUDDLE_CHANCE = 0.09f;
const float CRACK_CHANCE = 0.09f;

// Decor visual scale
const float COBWEB_SCALE = 0.62f;
const float CHAIN_SCALE = 0.78f;
const float TORCH_SCALE = 0.80f;
const float TORCH_LIGHT_RADIUS_TILES = 1.85f;

// Debug speed slider
const float DEBUG_SPEED_MIN = 60.0f;
const float DEBUG_SPEED_MAX = 700.0f;

// Shared colors
const Color BG_CLEAR = {8, 7, 12, 255};
const Color DARKNESS_EDGE = {5, 4, 10, 224};
const Color HUD_PANEL_BG = {10, 8, 16, 205};
const Color HUD_PANEL_BORDER = {115, 42, 48, 225};
const Color HUD_EXIT_OPEN_BORDER = {70, 190, 155, 235};

const Color BANNER_DEFAULT_COLOR = {230, 195, 130, 255};
const Color BANNER_GOLD_COLOR = {235, 200, 135, 255};
const Color BANNER_ERROR_COLOR = {245, 115, 115, 255};
const Color BANNER_UNLOCK_COLOR = {140, 250, 210, 255};
const Color BANNER_LEVEL_START_COLOR = {170, 235, 210, 255};
const Color BANNER_LURE_COLOR = {140, 225, 245, 255};

// Lore notes shown when opening chests
const char* const LORE_NOTES[5] = {
    "Lore Note I: \"The bells stopped ringing the night The Confessor sealed the choir.\"",
    "Lore Note II: \"Every corridor loops back for those who listen to the rhythm in the dark.\"",
    "Lore Note III: \"He counts our footsteps from the nave. Never stop moving when the beat turns.\"",
    "Lore Note IV: \"Five iron seals bind the outer gate; five truths buried in the dead ends.\"",
    "Lore Note V: \"The last key turns. Step through the perimeter gate and face The Confessor.\""
};
