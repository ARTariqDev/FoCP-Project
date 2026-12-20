#ifndef PENALTY_CONSTANTS_HPP
#define PENALTY_CONSTANTS_HPP

// All tunable constants for the Night Watch Penalty section live here.
// Edit any value in this file and rebuild (`mingw32-make run penalty` or `mingw32-make run`).

// Core array limits (kept global so debug/ and main.cpp can read them directly)
constexpr int PENALTY_NUM_ENTRIES   = 4;   // left corridor, iron grate, right catacomb, rear alcove
constexpr int PENALTY_FACE_VARIANTS = 3;   // hollow, split-jaw, watcher
constexpr int PENALTY_MAX_PARTICLES = 96;

namespace penalty {

// Standalone launcher window
constexpr int   WIN_WIDTH            = 1280;
constexpr int   WIN_HEIGHT           = 720;
constexpr int   TARGET_FPS           = 60;
constexpr int   STANDALONE_MAX_LEVEL = 8;

// Difficulty & monster scaling (1 monster at Lvl 1, +1 every 2 levels up to 4)
constexpr int   MAX_DIFFICULTY_TIER      = 6;
constexpr int   LEVELS_PER_EXTRA_MONSTER = 2;
constexpr float SHIFT_BASE_SEC           = 24.0f;
constexpr float SHIFT_ADD_PER_TIER       = 3.0f;
constexpr float FIRST_SPAWN_DELAY        = 2.0f;
constexpr float SPAWN_CD_MIN_BASE        = 3.6f;
constexpr float SPAWN_CD_MIN_STEP        = 0.28f;
constexpr float SPAWN_CD_MIN_FLOOR       = 1.9f;
constexpr float SPAWN_CD_MAX_BASE        = 5.0f;
constexpr float SPAWN_CD_MAX_STEP        = 0.34f;
constexpr float SPAWN_CD_MAX_FLOOR       = 2.9f;
constexpr float LATE_SHIFT_FRACTION      = 0.28f;
constexpr float LATE_SHIFT_SPAWN_MULT    = 0.88f;
constexpr int   HIDDEN_SPAWN_CHANCE_PCT  = 82;

// Monster approach speed (lower break-in duration = faster monster) & warning triggers
constexpr float BREAKIN_MIN_BASE      = 10.5f;
constexpr float BREAKIN_MIN_STEP      = 0.65f;
constexpr float BREAKIN_MIN_FLOOR     = 6.5f;
constexpr float BREAKIN_MAX_BASE      = 13.0f;
constexpr float BREAKIN_MAX_STEP      = 0.72f;
constexpr float BREAKIN_MAX_FLOOR     = 8.2f;
constexpr float REPEL_ANIM_DURATION   = 0.55f;
constexpr float MID_CUE_PROGRESS      = 0.45f;
constexpr float BREATH_START_PROGRESS = 0.72f;
constexpr float BREATH_REPEAT_SEC     = 1.75f;
constexpr float HEARTBEAT_START       = 0.45f;
constexpr float HEARTBEAT_SLOW_SEC    = 0.98f;
constexpr float HEARTBEAT_FAST_SEC    = 0.36f;

// Flashlight beam, recharge & hit detection
constexpr float FLASH_CD_BASE           = 0.52f;
constexpr float FLASH_CD_STEP           = 0.025f;
constexpr float FLASH_CD_FLOOR          = 0.38f;
constexpr float DIM_BEAM_RADIUS         = 270.0f;
constexpr float BURST_BEAM_RADIUS       = 500.0f;
constexpr float FLASH_HIT_BEAM_MULT     = 0.96f;
constexpr float FLASH_HIT_SIZE_MULT     = 0.45f;
constexpr float FLASH_VISUAL_SEC        = 0.30f;
constexpr float FLASH_GLARE_START       = 0.28f;
constexpr float FLASH_GLARE_FADE_SPEED  = 1.45f;
constexpr float DIM_BEAM_READY_BRIGHT   = 0.94f;
constexpr float DIM_BEAM_RECHARGE_BRIGHT= 0.72f;
constexpr float DIM_OUTER_SCALE         = 1.28f;
constexpr float DIM_INNER_SCALE         = 0.65f;

// Ambient lighting (0 = pitch black, 255 = full bright) & flicker
constexpr float AMBIENT_CELL_R    = 68.0f;
constexpr float AMBIENT_CELL_G    = 65.0f;
constexpr float AMBIENT_CELL_B    = 78.0f;
constexpr float AMBIENT_PASSAGE_R = 40.0f;
constexpr float AMBIENT_PASSAGE_G = 38.0f;
constexpr float AMBIENT_PASSAGE_B = 50.0f;
constexpr float AMBIENT_DAWN_R    = 238.0f;
constexpr float AMBIENT_DAWN_G    = 218.0f;
constexpr float AMBIENT_DAWN_B    = 192.0f;
constexpr float DAWN_FADE_SEC     = 1.5f;
constexpr float FLASH_BOUNCE_R    = 70.0f;
constexpr float FLASH_BOUNCE_G    = 65.0f;
constexpr float FLASH_BOUNCE_B    = 58.0f;
constexpr float FLICKER_BASE      = 0.95f;
constexpr float FLICKER_AMP       = 0.05f;
constexpr float FLICKER_FREQ_A    = 20.0f;
constexpr float FLICKER_FREQ_B    = 6.3f;

// Camera parallax, view dash, phase timers & screen shake
constexpr float MAX_FRAME_DT          = 0.05f;
constexpr float VIEW_SWITCH_SEC       = 0.14f;
constexpr float VIEW_INPUT_LOCK_SEC   = 0.02f;
constexpr float PARALLAX_MAX_X        = 16.0f;
constexpr float PARALLAX_MAX_Y        = 9.0f;
constexpr float PARALLAX_FOLLOW_SPEED = 8.0f;
constexpr float BG_OVERSCAN_X         = 34.0f;
constexpr float BG_OVERSCAN_Y         = 22.0f;
constexpr float SHAKE_FLASH_SEC       = 0.11f;
constexpr float SHAKE_FLASH_POWER     = 4.5f;
constexpr float SHAKE_REPEL_SEC       = 0.20f;
constexpr float SHAKE_REPEL_POWER     = 8.0f;
constexpr float SHAKE_JUMPSCARE_SEC   = 1.45f;
constexpr float SHAKE_JUMPSCARE_POWER = 28.0f;
constexpr float INTRO_DURATION        = 2.3f;
constexpr float INTRO_FADE_START      = 1.8f;
constexpr float INTRO_SKIP_DELAY      = 0.35f;
constexpr float JUMPSCARE_DURATION    = 1.45f;
constexpr float JUMPSCARE_LUNGE_SEC   = 0.24f;
constexpr float JUMPSCARE_SCALE_START = 0.65f;
constexpr float JUMPSCARE_SCALE_END   = 1.22f;
constexpr float JUMPSCARE_STROBE_HZ   = 28.0f;
constexpr float RETRY_INPUT_DELAY     = 0.40f;
constexpr float VICTORY_INPUT_DELAY   = 0.90f;
constexpr float VICTORY_FADE_SEC      = 0.80f;

// Monster visuals, directional cues & particles
constexpr float MONSTER_SIZE_FAR      = 145.0f;
constexpr float MONSTER_SIZE_NEAR     = 520.0f;
constexpr float MONSTER_JITTER_BASE   = 1.5f;
constexpr float MONSTER_JITTER_GROWTH = 4.2f;
constexpr float MONSTER_JITTER_REPEL  = 14.0f;
constexpr float PEEK_START_PROGRESS   = 0.35f;
constexpr float EYE_GLINT_PROGRESS    = 0.25f;
constexpr float EDGE_KEY_PROGRESS     = 0.28f;
constexpr float EDGE_DANGER_PROGRESS  = 0.62f;
constexpr float EDGE_PULSE_SLOW       = 4.0f;
constexpr float EDGE_PULSE_FAST       = 14.0f;
constexpr float CUE_DEFAULT_SEC       = 2.0f;
constexpr float CUE_BREATH_SEC        = 1.65f;
constexpr float CUE_REPEL_SEC         = 1.40f;
constexpr float CUE_FADE_SEC          = 0.45f;
constexpr int   PARTICLE_REPEL_LIGHT  = 28;
constexpr int   PARTICLE_REPEL_BLOOD  = 14;
constexpr float PARTICLE_SPEED_MIN    = 65.0f;
constexpr float PARTICLE_SPEED_MAX    = 290.0f;
constexpr float PARTICLE_DRAG         = 3.2f;
constexpr float PARTICLE_LIFE_MIN     = 0.28f;
constexpr float PARTICLE_LIFE_MAX     = 0.72f;
constexpr float PARTICLE_SIZE_MIN     = 3.0f;
constexpr float PARTICLE_SIZE_MAX     = 7.5f;

// Audio volumes (0.0 to 1.0), loop timers & stereo pan (1.0 = left, 0.0 = right)
constexpr float AMBIENT_LOOP_SEC      = 5.8f;
constexpr float AMBIENT_FIRST_DELAY   = 0.1f;
constexpr float PAN_LEFT              = 0.90f;
constexpr float PAN_CENTER            = 0.50f;
constexpr float PAN_RIGHT             = 0.10f;
constexpr float VOL_AMBIENT           = 0.28f;
constexpr float VOL_DOOR_MOVE         = 0.55f;
constexpr float VOL_FLASH_BURST       = 0.85f;
constexpr float VOL_EMPTY_CLICK       = 0.60f;
constexpr float VOL_REPEL_SHRIEK      = 0.90f;
constexpr float VOL_JUMPSCARE         = 0.98f;
constexpr float VOL_DAWN_CHIME        = 0.90f;
constexpr float VOL_APPROACH_BASE     = 0.58f;
constexpr float VOL_APPROACH_SCALE    = 0.34f;
constexpr float VOL_BREATH_NEAR       = 0.95f;
constexpr float VOL_BREATH_FAR        = 0.65f;
constexpr float VOL_HEARTBEAT_MIN     = 0.25f;
constexpr float VOL_HEARTBEAT_SCALE   = 0.48f;

// Font settings
constexpr int   FONT_BASE_SIZE        = 72;
constexpr float FONT_TITLE_SPACING    = 1.8f;
constexpr float FONT_UI_SPACING       = 1.0f;

} // namespace penalty

#endif
