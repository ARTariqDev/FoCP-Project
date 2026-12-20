# Running the games with Make

Run these commands from the FoCP-Project directory. Running `make run` (or `mingw32-make run` on Windows) builds and launches the full unified game (`rythm_hell`) with the Main Menu, Confessor prologue/interrogations, and all 3 gameplay modules connected.

You can also run each standalone module directly using `maze`, `rythm`, or `penalty`.

## macOS

Install the Xcode Command Line Tools and Raylib if they are not already installed:

```sh
xcode-select --install
brew install raylib
```

Run the full game (Main Menu + Confessor + Maze + Rhythm + Penalty):

```sh
make run
```

Or run an individual standalone module:

```sh
make run maze
make run rythm
make run penalty
```

To build all executables without launching them, run `make all`. To remove the
generated executables, run `make clean`.

## Windows

Install the Raylib Windows package (the default setup is `C:\raylib`) and make
sure MinGW's `mingw32-make` is available in PowerShell.

Run the full game:

```powershell
mingw32-make run
```

Or run an individual standalone module:

```powershell
mingw32-make run maze
mingw32-make run rythm
mingw32-make run penalty
```

To build all executables without launching them, run `mingw32-make all`. To remove
the generated executables, run `mingw32-make clean`.

If Raylib is installed in a different location, pass its `src` directory as
`RAYLIB_PATH`, for example:

```powershell
mingw32-make RAYLIB_PATH=C:/raylib/raylib/src run
```

## Shareable Builds (Windows `.exe` & Browser)

GitHub Actions workflows in `.github/workflows/` automatically build shareable packages on every push to `main`:

- **Windows (`build-windows.yml`):** Compiles a static `rythm_hell.exe` with Raylib 5.5 (MinGW-w64) and bundles all runtime asset folders into `RythmHell-Windows.zip` (also attached to GitHub Releases on `v*` tags).
- **Web (`build-web.yml`):** Compiles a WebAssembly build with Emscripten (`-sASYNCIFY`), uploads `RythmHell-Web.zip`, and deploys to GitHub Pages (`https://artariqdev.github.io/FoCP-Project/`).

# Main Menu, Save System, Tutorials & Pixel UI

- **Main Menu (`RYTHM HELL`):** Launching `rythm_hell` opens a pitch-black title screen with `NEW GAME`, `LOAD GAME`, `TUTORIAL`, and `EXIT`, plus your overall best time across completed levels.
- **Retro Pixel Style & Transitions:** All screens share a crisp Undertale/Omori-style bitmap pixel font (`assets/pixel_font.fnt` + `assets/pixel_font.png` loaded with nearest-neighbor scaling), sharp double-bordered pixel boxes, and smooth black fade-in/fade-out transitions between sequences.
- **Automatic Saving (`data/level.json`, `data/notes.json`, `data/highscores.json`):**
  - `data/level.json` saves `last_completed_level` after each cleared level.
  - `data/notes.json` saves `collected_notes`, `confessed_levels`, and `penalty_revealed_levels` (reset when starting a `NEW GAME`).
  - `data/highscores.json` saves your fastest completion time per level (`level_best_times`) and your `overall_best_time` (the sum of all 10 level best times once all 10 are cleared). **High scores always persist, even when starting a `NEW GAME`.**
- **Opening Confrontation & Tutorials:** Every `NEW GAME` starts with The Confessor's opening confrontation (skippable with `TAB`/`ESC`), followed by just-in-time visual tutorials (`tutorial.cpp`) the first time you enter the Maze, Rhythm Ritual, and Night Watch Penalty in that run. A full 3-page `TUTORIAL` is also available anytime from the Main Menu or Pause Menu.
- **Pause & Exit Menu:** Press `ESC` or `P` (or click the top-right pause button) during maze gameplay to freeze the game and resume, open the tutorial, restart the level, return to the Main Menu, or exit the game.
- **Unified Debug Mode (`Ctrl + Q` / `F1`):** Every section (`Maze`, `Rhythm`, `Penalty`, `Confessor`) has a debug toggle on `Ctrl + Q` (and `F1` as a quick alias). Rhythm, Penalty, and Confessor debug panels live together in the `debug/` folder.

# Game Modules

The game is divided into distinct modules connected through the root `main.cpp` across 10 levels (Abdur Rehman Tariq, Ahmad Hamza, and Muhammad Asad Rehman each built a core gameplay module, with the Confessor module tying the story together).

## MAZE Game (Made by Abdur Rehman Tariq)

### Overview

The first module. The goal of the maze is to avoid the "Stalker", unlock `N` compulsory chests along the way, and escape through the outer-perimeter exit as fast as possible. Across 10 levels, `N` follows `(level + 1) / 2` (`1, 1, 2, 2, 3, 3, 4, 4, 5, 5` — 1 chest on Levels 1-2 up to 5 chests on Levels 9-10).

In the full game, keys are not free pickups. Reaching a chest pauses the maze and opens a red pixel-art ritual prompt; press `Enter` or `Space` to start the Rhythm Challenge (Module 2), or `Esc` to leave it for later. Passing (>= 50% hits) awards the key and saves 2-3 torn lore papers (`3` on Levels 1-2, `2` per chest on Levels 3-10) in `data/notes.json`. Failing alerts the Stalker to that exact chest tile once the maze resumes.

### Player Mechanics

- **Walk & Sprint:** Move with the Arrow Keys and hold `Shift` to sprint. Running drains a stamina bar (which refills when walking or standing still; hitting 0 causes temporary exhaustion until stamina recovers to 25%).
- **Spacebar Lures:** Press `Space` to drop a wind-up bell lure on your current tile. It rings for 5.0 seconds, drawing the Stalker to that tile and holding it there. Lure count scales from 3 (Levels 1-2) up to 7 (Levels 9-10).
- **Stopwatch & Best Times:** There is no countdown timer or timeout death. The HUD tracks elapsed maze time (`MM:SS`) alongside your `BEST` time for the current level. Clearing a level updates `data/highscores.json` if you beat your previous record. Getting caught by the Stalker triggers a full-screen jumpscare and lets you retry the current level.

### Maze Generation

Randomized Prim's algorithm is used to generate each maze so every run is different. The grid starts filled with walls, carves from the top-left odd cell `(1, 1)`, and repeatedly connects random frontier cells 2 tiles away into a spanning tree with no isolated pockets. Prim's naturally creates lots of dead ends, which fits the horror theme well.

After Prim's finishes, 5% to 10% of dead-end interior walls are removed to create loops so the player actually has escape routes around a corridor-blocking monster. The locked exit is placed along the outer perimeter at the farthest reachable point from spawn. Chest locations are procedural: the generator prefers distant dead ends, then other high-distance floor tiles, and finally fallback tiles away from spawn. Their rhythm levels are assigned by the order the player collects them, not by fixed map coordinates.

### Stalker / Monster Mechanics

The Stalker spawns in the bottom-right corner (opposite the player's top-left spawn) and navigates the grid using Breadth-First Search (BFS). In its default searching state, it picks random walkable tiles inside a ring around the player rather than targeting your exact tile. That BFS search radius tightens each level (from `5-12` tiles on Level 1 down to `1-3` tiles on Level 10), keeping the pressure up as the maze gets bigger. You can also hear its stereo-panned footsteps and a proximity heartbeat when it gets close.

Visually, the Stalker transforms across 5 chunky pixel-art stages (with matching pixelated jumpscares) as you descend through Levels 1-10: keeping the original skull demon for Levels 1-2, then gradually revealing the silhouette of Julian's wife Clara while staying visibly eerie and monstrous through the final stage.

There is a Debug Menu accessible with `Ctrl + Q` (or `F1`) to view the full maze top-down, inspect the Stalker's BFS path, vision cone, hearing rings, and search radius, adjust player speed, simulate a chest alert, pause the stopwatch, test Rhythm/Penalty, or jump straight to any level (1-10).

The Stalker evaluates its 4 primary states every frame in strict priority order:

1. **LURE (Highest Priority, 5s Sound Active):** Triggered when a lure is placed with `Spacebar`. Even if the Stalker is chasing you or alerted by a failed chest, `LURE` takes precedence. While a lure is active, the monster skips past you even if you are in its path, uses BFS to reach the lure's exact tile, and stays there for the full 5 seconds before transitioning back.
2. **LINE OF SIGHT (CHASE) / ALERTED:**
   - **Line of Sight (Chase):** The Stalker has a 130-degree forward vision cone. If you walk quietly behind it outside 2.5 tiles, it will not snap around, letting you use stealth. Getting within 2.5 tiles behind it (or sprinting within 4.2 tiles, since running is louder) startles it into `CHASE`. Once chasing, it follows you via BFS until you both break line of sight and move outside its chase-break radius.
   - **Alerted (Failed Rhythm < 50%):** Losing a rhythm challenge alerts the monster and sends it via BFS to the exact tile of the failed chest once the maze resumes (still yielding to a `Spacebar` lure if dropped immediately).
3. **SEARCHING (Default State):** When no lure is active, no chase is ongoing, and no chest alert is pending, the monster patrols random walkable tiles inside its current level's search ring around the player using BFS.
4. **JUMPSCARE (Capture):** If the monster collides with the player (and no lure is distracting it), gameplay freezes and triggers the level's stage-matched jumpscare sequence with a retry screen.

### How the code is organized

- **`main.cpp` (project root):** Sets up the shared Raylib window and audio device, draws the pitch-black Main Menu (with persistent overall best time), manages `data/level.json`, `data/notes.json`, and `data/highscores.json`, tracks per-New-Game tutorial flags, and connects the Confessor, Maze, Rhythm, Penalty, and Tutorial screens together using callbacks.
- **`tutorial.cpp` & `ui_fonts.hpp`:** Draws the 3-page visual tutorial (`RunTutorialScreen()`) and per-section New Game tutorials (`RunSectionTutorial()`), loads the shared pixel bitmap font (`assets/pixel_font.fnt`), and provides `drawPixelBox()` and `drawFadeOverlay()`.
- **`maze/` (grouped into subfolders like `penalty/`):**
  - **`maze/app/main.cpp`:** Thin standalone launcher for `make run maze`.
  - **`maze/core/config.hpp` & `maze/core/internal.hpp`:** Central gameplay constants (speeds, stamina, lantern, volumes, decor chances) and shared structs/helpers.
  - **`maze/levels.hpp`:** `getLevelConfig(level)` calculates each level's odd grid dimensions (`15x21` to `33x39`), chest count (`(level + 1) / 2`), lure count, monster speeds, and shrinking BFS search radii for Levels 1 to 10.
  - **`maze/highscores.hpp`:** Header-only helper to load, update, and save persistent per-level and overall best times in `data/highscores.json`.
  - **`maze/maze.hpp` & `maze/world/maze.cpp`:** Holds the 2D `Cell` grid (`WALL`, `FLOOR`, `CHEST`, `EXIT`), runs Randomized Prim's generation, carves the 5%-10% post-generation loops (`addDeadEndLoops()`), computes BFS distances, and places the outer-perimeter exit and compulsory chests.
  - **`maze/world/decor.cpp`:** Procedurally places and draws torches, chains, cobwebs, blood stains, bones, puddles, and floor cracks.
  - **`maze/resources/assets.cpp`:** Loads and unloads maze sprites, all 5 Stalker transformation sheets/jumpscares, sounds, ambience, and the procedural lantern darkness mask, plus stereo-panned footsteps.
  - **`maze/gameplay/physics.cpp`:** Handles tile-edge collision with corner sliding (`moveAndCollide()`), stamina/exhaustion, walk/run animation, chest note unlocking, Confessor exit triggers, and recording best times.
  - **`maze/render/render.cpp`:** Draws maze tiles, active lures, player/stage-matched monster sprites, the lantern darkness overlay, jumpscares, and end-of-level screens (with `Time`, `Best`, and `NEW BEST!`).
  - **`maze/ui/hud.cpp` & `maze/ui/debug.cpp`:** Draws the sharp pixel-boxed HUD (including count-up stopwatch and best time), status banners, Pause Menu, and `Ctrl+Q` Debug Mode sidebar/overlays.
  - **`maze/loop/section.cpp`:** Runs `RunMazeSection()` for the main maze gameplay loop, level fade-ins, camera tracking, lures, and stopwatch.
- **`monster/monster.hpp` & `monster/monster.cpp`:** Implements `computeBfsPath()` for shortest-path grid navigation, `canDetectPlayer()` for the 130-degree vision cone plus close/sprint hearing checks, and `update()` for the priority state machine and directional walk animation.

## CONFESSOR MODULE (`confessor/`)

First-person, FNAF 6 audio-log style interrogation scene connecting all 10 chapters of the story—Julian (a devoted violinist/composer) and his wife Clara (a church choir singer). Trapped in purgatory, Julian signed a devil's pact out of love to save Clara from illness, only to let obsession, cowardice, and silence poison it. Each level reveals torn memories showing both his genuine devotion and his failures.

- **Opening Confrontation (`RunConfessorPrologue()`):** Plays on every `NEW GAME` (skippable via `TAB`/`ESC`). The Confessor tells you where you are, asks *"Can you recall your sins?"*, listens to your reply, and casts you into the labyrinth below to recover the truth.
- **Post-Level Interrogation (`RunConfessorSection()`):** After clearing each level's maze, you sit across from the pixelated hooded Confessor in a candlelit booth with animated cassette reels and synthesized WAV SFX (`confessor/sounds/`).
  - **Clickable Notes:** Papers collected from that level's chests appear on the wooden desk; click any paper to expand it full-screen for close reading, and use `PAST NOTES` to browse earlier levels' notes stored in `data/notes.json`.
  - **Questions & Confession:** Answer 1-2 multiple-choice sequence questions deducible from cross-referenced note clues, ending with a multiple-choice **"CONFESS YOUR SIN"** prompt. Every answer asks **"ARE YOU SURE?"** before locking in.
  - **Win / Fail:** Getting everything right earns absolution for that chapter and advances to the next level. Getting any question wrong casts you into the **Night Watch Penalty**.
- **Revelation Screen (`RunRevelationScreen()`):** Surviving the Night Watch Penalty reveals the true sequence of events and the sin you had to confess to before advancing.
- **Debug (`Ctrl + Q` / `F1`):** Shows phase, question number, and answer letter; buttons to highlight the right option, auto-pick the correct answer, instant pass, trigger penalty, or temporarily unlock all notes on the desk.

### Files

- **`confessor/confessor.hpp` & `confessor/confessor.cpp`:** Implements `RunConfessorPrologue()`, `RunConfessorSection()`, and `RunRevelationScreen()`.
- **`confessor/lore.hpp` & `confessor/lore.cpp`:** Holds all 62 unique lore notes and all 10 chapters' sequence/sin questions.
- **`confessor/notes_save.hpp` & `confessor/notes_save.cpp`:** Reads and writes `data/notes.json`.
- **`confessor/assets/` & `confessor/sounds/`:** Pixelated confessional background, hooded Confessor sprite, parchment texture, and 10 synthesized audio-log/paper/bell/gavel WAV files.

## PENALTY Game (Made by Ahmad Hamza)

First-person Night Watch survival defense mode (`penalty/penalty.hpp`, `penalty/loop/`, `penalty/gameplay/`, `penalty/lighting/`, `penalty/ui/`, `penalty/screens/`, and standalone launcher `penalty/app/main.cpp`).

Triggered whenever you answer wrongly during The Confessor's interrogation (and testable from Maze Debug Mode or `make run penalty`). Trapped in a dark dungeon cell from `12:00 AM` to `6:00 AM`, listen for footsteps, chains, and breathing across 4 approaches—**Left Corridor (`A`)**, **Iron Grate (`W`)**, **Right Catacomb (`D`)**, and **Rear Alcove (`S`)**—and flash intruders (`L-Click` / `Space`) before they break in. Surviving unlocks The Confessor's **Revelation** screen showing the truth for that chapter.

Press `Ctrl + Q` (or `F1`) to open the Penalty debug panel (`debug/penalty_debug.cpp`) with live threat percentages, instant survive, trigger jumpscare, force spawn threat, and freeze shift timer.

## Rhythm Challenge (Made by Muhammad Asad Rehman)

### What the game is

A punchy, four-lane rhythm game made with Raylib that starts after the player accepts a chest prompt in the Maze (or from its standalone title screen via `make run rythm`). Rhythm levels increase in difficulty and duration:

- **Level 1:** `15 seconds`
- **Level 2:** `30 seconds`
- **Level 3:** `45 seconds`
- **Level 4:** `60 seconds`

Maze chests use these rhythm levels in collection order. A maze with one chest uses Rhythm Level 2. Mazes with two, three, or four chests use Levels `1-2`, `1-3`, or `1-4`, respectively. For additional chests, Levels 3 and 4 alternate after the fourth chest (for example, five chests use `1, 2, 3, 4, 3`).

Skulls fall down a crisp, tutorial-matching 4-lane pixel highway straight **onto** the `D / 1`, `F / 2`, `J / 3`, `K / 4` receptor keycap boxes, with the hit line centered directly through the letters. Halfway through each ritual, paired notes occasionally drop for extra tension.

### Starting and playing

- On the standalone title screen, press any key or click **Begin the Ritual**. From a maze chest, accept the prompt with `Enter` or `Space`; the selected ritual starts directly.
- Use **D, F, J, K** or their alternatives **1, 2, 3, 4**, from left lane to right lane.
- Press the matching key when a skull lands on its letter box. Keycaps light up both when a skull enters the target zone and when you press the key.
- A skull that passes the hit area counts as a miss. Tapping an empty/wrong lane simply shows **OFF BEAT** without destroying a passing note so you can still recover.

### Scoring and survival

Hit windows are proportional to the receptor keycap height (`keyH`) so timing feels generous and consistent across every monitor resolution:

| Distance from key center | Result |
| --- | --- |
| Up to `0.42 * keyH` | 5 points - **AMAZING** |
| Up to `0.85 * keyH` | 3 points - **PERFECT** |
| Up to `1.28 * keyH` | 2 points - **GREAT** |
| Up to `1.75 * keyH` | 1 point - **GOOD** |

The `notePerfect.mp3` sound plays for a 3-point **PERFECT** hit. You need to hit at least **50%** of all notes to unlock the chest. If that becomes impossible, the ritual fails immediately; otherwise, the result is shown when the ritual finishes and all notes have been resolved.

Press `Ctrl + Q` (or `F1`) to open the Rhythm debug panel (`debug/rythm_debug.cpp`), which draws the live `HIT` / `2PT` / `PERF` / `AMZ` lines right across the keycaps and provides **Instant Win (Skip)**, **Instant Fail**, **Skip +10s**, **Auto-Hit**, and **Hit Radii** toggles.

### How the code is organized

The rhythm logic lives in `rythm/rythm.cpp` (`RunRhythmSection()`), with `rythm/main.cpp` acting as the standalone window wrapper and `debug/rythm_debug.cpp` providing the debug panel and radius overlay. It loads its art and sounds, runs the active screen one frame at a time, and returns the win/fail outcome back to the caller.

- **Game screens:** A state remembers which screen is active: `TITLE` waits to start, `PLAYING` runs the rhythm game, `WIN` shows success, and `SCARE` shows the failure effect.
- **`GetRhythmDurationForLevel()` & `BuildChart()`:** Picks the level's ritual duration (`15s` to `60s`) and generates the randomized skull chart with paired notes in the second half.
- **`startGame()`:** Resets the timer, score, misses, notes, and monster, then starts the music.
- **Playing a note:** Checks pressed lane keys (ignoring `Ctrl`-held debug combos) against nearby skulls centered on the keycap row and awards points based on distance.
- **`registerMiss()` and `failGame()`:** Counts misses and paces the monster's steps. If the 50% hit goal can no longer be met, stops the music, plays the scare sound, and switches to `SCARE`.
- **Monster helpers:** `UpdateThreatBlood()` moves and creates blood drops. `DrawMonsterThreat()` draws the chained monster beside the lanes as it advances between step targets.
- **Cleanup:** Before returning, `RunRhythmSection()` releases all of its loaded images, sounds, music, and fonts.

### The monster and endings

As misses accumulate, the monster takes six slow steps in the space to the right of the lanes, paced across the misses allowed by the 50% survival goal. Chain rattling and falling blood accompany its movement. When the ritual fails, the full-screen monster scare plays for 2.4 seconds (and alerts the Stalker in the Maze). After a successful ritual, the win screen appears for 2 seconds and unlocks the chest's lore papers.

### Assets and running

The `rythm/assests` folder contains the title and gameplay backgrounds, door and monster artwork, and game audio. The project also uses shared artwork from `maze/assets/`, `assets/`, and `monster/assets/` relative to the project root.

From the project root, build and run the standalone Rhythm module on Windows with:

```powershell
mingw32-make rythm_game.exe
.\rythm_game.exe
```

(Or use `make run rythm` on macOS / `mingw32-make run rythm` on Windows, or `make run` for the full connected game. The build requires a C++17 compiler and Raylib.)

# Unified Debug Folder (`debug/`)

- **`debug/debug_ui.hpp`:** Shared `Ctrl + Q` / `F1` toggle helper and crisp pixel-styled debug panel/button drawing helpers.
- **`debug/rythm_debug.hpp` / `debug/rythm_debug.cpp`:** Rhythm debug overlay, hit-radius bands, Auto-Hit, Skip +10s, Instant Win/Fail.
- **`debug/penalty_debug.hpp` / `debug/penalty_debug.cpp`:** Penalty threat percentages, Freeze Shift, Force Spawn, Trigger Jumpscare, Instant Survive.
- **`debug/confessor_debug.hpp` / `debug/confessor_debug.cpp`:** Confessor answer highlight, Pick Correct Answer, Instant Pass, Trigger Penalty, All Notes toggle.
