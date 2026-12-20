#ifndef PENALTY_HPP
#define PENALTY_HPP

#include "raylib.h"

// Night watch penalty, played when the player fails the confessor's quiz.
// First person view of a dungeon cell: three passages in front, an alcove
// behind. Something creeps in from one of them and the player has to find it
// and flash it before its timer runs out.
//
// Layout:
//   app/        standalone launcher
//   core/       config, state reset, math helpers
//   resources/  textures, audio, fonts
//   world/      door geometry, movement, sound cues
//   gameplay/   threat spawning, flashing, shift loop
//   loop/       per-frame state machine
//   lighting/   darkness mask, scene, main draw
//   ui/         edge cues, hud, debug box
//   screens/    intro, jumpscare, retry, dawn
//
// Call RenderPenaltyLightMask() before BeginDrawing() and DrawPenalty() inside it.

constexpr int PENALTY_NUM_ENTRIES   = 4;   // left, grate, right, alcove
constexpr int PENALTY_FACE_VARIANTS = 3;
constexpr int PENALTY_MAX_PARTICLES = 96;

enum PenaltyOutcome {
    PENALTY_RUNNING = 0,
    PENALTY_SURVIVED,
    PENALTY_EXIT_TO_MENU
};

enum PenaltyPhase {
    PENALTY_PHASE_INTRO = 0,
    PENALTY_PHASE_ACTIVE,
    PENALTY_PHASE_JUMPSCARE,
    PENALTY_PHASE_RETRY,
    PENALTY_PHASE_VICTORY
};

// the order matters: entry i lives in view i + 1
enum RoomView {
    VIEW_CELL = 0,
    VIEW_LEFT_CORRIDOR,
    VIEW_IRON_GRATE,
    VIEW_RIGHT_CATACOMB,
    VIEW_REAR_ALCOVE
};

enum ThreatStatus {
    THREAT_INACTIVE = 0,
    THREAT_APPROACHING,
    THREAT_REPELLED
};

struct PenaltyConfig {
    int   level;
    float shiftDuration;
    int   maxConcurrentThreats;
    float spawnCooldownMin;
    float spawnCooldownMax;
    float breakInDurationMin;
    float breakInDurationMax;
    float flashCooldown;
    float dimBeamRadius;
    float burstBeamRadius;
};

struct GuiltThreat {
    bool         active;
    ThreatStatus status;
    int          entryIndex;
    int          variant;
    float        timer;
    float        breakInDuration;
    float        repelDuration;
    float        jitterSeed;
    bool         midCuePlayed;
    bool         breathCuePlayed;
    float        breathRepeatTimer;
};

struct PenaltyParticle {
    bool    active;
    Vector2 pos;
    Vector2 vel;
    float   life;
    float   maxLife;
    float   size;
    Color   color;
};

struct PenaltyAssets {
    bool      loaded;
    bool      audioReady;

    Texture2D viewTextures[5];
    bool      hasViewTexture[5];
    Texture2D faceTextures[PENALTY_FACE_VARIANTS];
    bool      hasFaceTexture[PENALTY_FACE_VARIANTS];
    Texture2D jumpscareTexture;
    bool      hasJumpscareTexture;

    Font      titleFont;
    bool      hasTitleFont;
    Font      uiFont;
    bool      hasUiFont;

    Sound     sfxAmbient;
    Sound     sfxFootsteps;
    Sound     sfxBreathing;
    Sound     sfxChainRattle;
    Sound     sfxBoneShift;
    Sound     sfxDoorMove;
    Sound     sfxFlashBurst;
    Sound     sfxEmptyClick;
    Sound     sfxRepelShriek;
    Sound     sfxHeartbeat;
    Sound     sfxJumpscare;
    Sound     sfxDawnChime;
};

struct PenaltyState {
    int             screenWidth;
    int             screenHeight;
    RenderTexture2D lightMask;
    bool            lightMaskLoaded;

    PenaltyConfig   config;
    PenaltyPhase    phase;
    RoomView        currentView;
    RoomView        pendingView;
    float           viewTransitionTimer;
    float           viewTransitionMax;

    float           phaseTimer;
    float           shiftTimeRemaining;
    float           totalElapsed;
    int             facesRepelled;
    int             flashesFired;
    int             attemptCount;
    bool            showDebugOverlay;
    bool            debugFreezeShift;

    Vector2         lookOffset;
    Vector2         beamPos;
    float           flashCooldownTimer;
    float           flashVisualTimer;
    float           flashVisualMax;
    float           flashGlareAlpha;
    float           ambientFlicker;

    float           screenShakeTimer;
    float           screenShakeIntensity;
    Vector2         currentShakeOffset;
    float           heartbeatTimer;
    float           ambientLoopTimer;
    int             jumpscareVariant;
    int             jumpscareEntry;

    char            audioCueText[64];
    float           audioCueTimer;
    Color           audioCueColor;

    GuiltThreat     threats[PENALTY_NUM_ENTRIES];
    float           nextSpawnTimer;
    PenaltyParticle particles[PENALTY_MAX_PARTICLES];
};

PenaltyConfig  GetPenaltyConfigForLevel(int level);

void           LoadPenaltyAssets(PenaltyAssets* assets);
void           UnloadPenaltyAssets(PenaltyAssets* assets);

void           InitPenalty(PenaltyState* state, int level, int screenWidth, int screenHeight);
void           ResetPenalty(PenaltyState* state, int level);
void           CleanupPenalty(PenaltyState* state);

PenaltyOutcome UpdatePenalty(PenaltyState* state, const PenaltyAssets* assets, float dt);
void           RenderPenaltyLightMask(const PenaltyState* state);
void           DrawPenalty(const PenaltyState* state, const PenaltyAssets* assets);

#endif
