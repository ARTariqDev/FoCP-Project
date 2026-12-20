#ifndef PENALTY_INTERNAL_HPP
#define PENALTY_INTERNAL_HPP

#include "penalty.hpp"

// Internal helpers shared across the penalty subfolders.
namespace penalty {

// core/util.cpp
float       clampf(float v, float lo, float hi);
float       lerpf(float a, float b, float t);
float       randf(float lo, float hi);
Color       withAlpha(Color c, float scale);
void        drawGlow(Vector2 center, float radius, Color inner, Color outer);
RoomView    entryToView(int entry);
const char* viewName(RoomView view);
const char* entryName(int entry);
float       entryPan(int entry, RoomView current);

// resources/font.cpp
void        loadFonts(PenaltyAssets& a);
void        unloadFonts(PenaltyAssets& a);
float       measureUiText(const PenaltyAssets* a, const char* text, float size, bool title = false);
void        drawUiText(const PenaltyAssets* a, const char* text, float x, float y, float size, Color col, bool title = false);
void        drawCenteredText(const PenaltyAssets* a, const char* text, float y, float size, Color col, bool title = false);

// world/
Vector2     monsterPos(const PenaltyState& s, int entry, float progress, float* size);
Rectangle   cellHotspot(int entry, int sw, int sh);
Rectangle   backBar(int sw, int sh);
void        switchView(PenaltyState& s, const PenaltyAssets* a, RoomView target);
bool        updateNavigation(PenaltyState& s, const PenaltyAssets* a);
void        playSfx(const PenaltyAssets* a, Sound snd, float volume, float pan, float pitch = 1.0f);
void        setCue(PenaltyState& s, const char* msg, Color col, float seconds = CUE_DEFAULT_SEC);
void        playApproachCue(PenaltyState& s, const PenaltyAssets* a, int entry, float intensity);

// gameplay/
void        spawnParticles(PenaltyState& s, Vector2 origin, int count, Color col);
void        trySpawnThreat(PenaltyState& s, const PenaltyAssets* a);
void        triggerFlash(PenaltyState& s, const PenaltyAssets* a);
void        updateActive(PenaltyState& s, const PenaltyAssets* a, float dt);

// lighting/, ui/, screens/
void        drawScene(const PenaltyState& s, const PenaltyAssets* a);
void        drawCues(const PenaltyState& s, const PenaltyAssets* a);
void        drawHud(const PenaltyState& s, const PenaltyAssets* a);
void        drawDebug(const PenaltyState& s, const PenaltyAssets* a);
void        drawOverlays(const PenaltyState& s, const PenaltyAssets* a);

}

#endif
