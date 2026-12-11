#ifndef PENALTY_HPP
#define PENALTY_HPP

#include "raylib.h"

// ============================================================================
// Rythm Hell — Night Watch Penalty Section (First-Person FNAF 4-Esque Mode)
// ----------------------------------------------------------------------------
// Triggered when the player fails The Confessor's Lore Quiz.
// Perspective : First-person dark purgatory bedroom (Center Hub, Left Hallway,
//               Center Closet, Right Corridor, Bed Behind You).
// Mechanics   : Listen to stereo-panned footsteps, closet rattles, bed rustles,
//               and close-range breathing; dash to the threatened doorway/spot
//               (WASD / Arrows / Click), aim your flashlight with the mouse,
//               and Left-Click / Space to BURST-FLASH intruders away before
//               their break-in timer expires and triggers a jumpscare.
// ============================================================================

constexpr int PENALTY_NUM_ENTRIES   = 4; // Left Hall, Closet, Right Hall, Bed
constexpr int PENALTY_FACE_VARIANTS = 3; // Hollow, Split-Jaw, Watcher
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

enum RoomView {
    VIEW_BEDROOM = 0,    // Center hub showing Left Door, Closet, Right Door
    VIEW_LEFT_HALL = 1,  // Peering down the left hallway
    VIEW_CLOSET = 2,     // Facing the cracked center wardrobe/closet
    VIEW_RIGHT_HALL = 3, // Peering down the right corridor
    VIEW_BED = 4         // Turned around facing the bed behind you
};

enum ThreatStatus {
    THREAT_INACTIVE = 0,
    THREAT_APPROACHING,  // Moving closer in 3 stages (Far -> Mid -> Doorstep)
    THREAT_REPELLED      // Blinded by burst-flash, shrieking & dissolving
};

struct PenaltyConfig {
    int   level;
    float shiftDuration;        // Total seconds from 12:00 AM to 6:00 AM
    int   maxConcurrentThreats; // 1 (Early), 2 (Mid), 3 (Late)
    float spawnCooldownMin;
    float spawnCooldownMax;
    float breakInDurationMin;   // Time from spawn to jumpscare
    float breakInDurationMax;
    float flashCooldown;        // Flashlight capacitor recharge seconds
    float dimBeamRadius;        // Always-on dim flashlight circle radius
    float burstBeamRadius;      // High-intensity burst-flash circle radius
};

struct GuiltThreat {
    bool         active;
    ThreatStatus status;
    int          entryIndex;       // 0=LeftHall, 1=Closet, 2=RightHall, 3=Bed
    int          variant;          // 0=Hollow, 1=SplitJaw, 2=Watcher
    float        timer;            // Elapsed time in current status
    float        breakInDuration;  // Total time allowed before jumpscare
    float        repelDuration;
    float        jitterSeed;
    bool         midCuePlayed;     // Second warning sound at ~45% progress
    bool         breathCuePlayed;  // FNAF 4 close breathing cue at ~72% progress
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

    // First-person pixel-art scene backgrounds (indexed by RoomView 0..4)
    Texture2D viewTextures[5];
    bool      hasViewTexture[5];

    // Transparent horror monster pixel sprites (0=Hollow, 1=SplitJaw, 2=Watcher)
    Texture2D faceTextures[PENALTY_FACE_VARIANTS];
    bool      hasFaceTexture[PENALTY_FACE_VARIANTS];

    // Full-screen pixel-art jumpscare
    Texture2D jumpscareTexture;
    bool      hasJumpscareTexture;

    // Horror audio cues loaded from penalty/sounds/*.wav
    Sound     sfxAmbient;
    Sound     sfxFootsteps;
    Sound     sfxBreathing;
    Sound     sfxClosetRattle;
    Sound     sfxBedRustle;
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
    float           viewTransitionTimer; // Short dark dash blink between spots
    float           viewTransitionMax;

    float           phaseTimer;
    float           shiftTimeRemaining;
    float           totalElapsed;
    int             facesRepelled;
    int             flashesFired;
    int             attemptCount;
    bool            showDebugOverlay;

    // First-person look & flashlight state
    Vector2         lookOffset;          // Smooth mouse parallax offset
    Vector2         beamPos;             // Current flashlight aim target
    float           flashCooldownTimer;
    float           flashVisualTimer;
    float           flashVisualMax;
    float           flashGlareAlpha;
    float           ambientFlicker;

    // Tension & audio feedback
    float           screenShakeTimer;
    float           screenShakeIntensity;
    Vector2         currentShakeOffset;
    float           heartbeatTimer;
    float           ambientLoopTimer;
    int             jumpscareVariant;
    int             jumpscareEntry;

    // Subtle subtitle/audio cue indicator (helps accessibility & tension)
    char            audioCueText[64];
    float           audioCueTimer;
    Color           audioCueColor;

    // Entities
    GuiltThreat     threats[PENALTY_NUM_ENTRIES]; // At most 1 threat per entry point
    float           nextSpawnTimer;
    PenaltyParticle particles[PENALTY_MAX_PARTICLES];
};

// ----------------------------------------------------------------------------
// Public Module API
// ----------------------------------------------------------------------------

PenaltyConfig  GetPenaltyConfigForLevel(int level);
void           LoadPenaltyAssets(PenaltyAssets* assets);
void           UnloadPenaltyAssets(PenaltyAssets* assets);

void           InitPenalty(PenaltyState* state, int level, int screenWidth, int screenHeight);
void           ResetPenalty(PenaltyState* state, int level);
PenaltyOutcome UpdatePenalty(PenaltyState* state, const PenaltyAssets* assets, float dt);

// Call RenderPenaltyLightMask() BEFORE BeginDrawing(), and DrawPenalty() INSIDE BeginDrawing().
void           RenderPenaltyLightMask(const PenaltyState* state);
void           DrawPenalty(const PenaltyState* state, const PenaltyAssets* assets);
void           CleanupPenalty(PenaltyState* state);

#endif // PENALTY_HPP
