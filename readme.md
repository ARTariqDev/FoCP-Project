# Running the games with Make

Run these commands from the FoCP-Project directory. Running `make run` (or `mingw32-make run` on Windows) builds and launches the full unified game (`rythm_hell`) with the Main Menu and all 3 modules connected.

You can also run each standalone module directly using `maze`, `rythm`, or `penalty`.

## macOS

Install the Xcode Command Line Tools and Raylib if they are not already installed:

```sh
xcode-select --install
brew install raylib
```

Run the full game (Main Menu + Maze + Rhythm + Penalty):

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

# Main Menu, Save System, Tutorial & Pause

- **Main Menu (`RYTHM HELL`):** Launching `rythm_hell` opens a pitch-black title screen with `NEW GAME`, `LOAD GAME`, `TUTORIAL`, and `EXIT`.
- **Automatic Saving (`level.json`):** After each completed level, your progress is automatically saved to `level.json` (`last_completed_level`). Clicking `NEW GAME` resets `level.json`, shows the visual tutorial first, and starts Level 1. Clicking `LOAD GAME` automatically loads the most recently completed level.
- **Visual Tutorial:** A 3-page sprite-based guide (`tutorial.cpp`) showing controls, stamina, chests/exit, Stalker vision/hearing, Spacebar lures, Rhythm Ritual lanes, and Night Watch Penalty. It opens automatically on every `NEW GAME` and can also be opened anytime from the Main Menu or Pause Menu.
- **Pause & Exit Menu:** Press `ESC` or `P` (or click the top-right pause button) during gameplay to freeze the game and resume, open the tutorial, restart the level, return to the Main Menu, or exit the game.

# Game Modules

The game is divided into 3 distinct modules (to make development easier). Each of us (Abdur Rehman Tariq, Ahmad Hamza, Muhammad Asad Rehman) worked on 1 section each. All 3 modules are now connected through the root `main.cpp` across 10 levels.

## MAZE Game (Made by Abdur Rehman Tariq)

### Overview

The first module. The goal of the maze is not just to reach the exit, but to survive the countdown timer, avoid the "Stalker" monster, and collect keys from `N` compulsory chests to unlock the exit along the outer perimeter. Across 10 levels, `N` follows `level / 2` (0 chests on Level 1 as an intro, up to 5 chests on Level 10: `0, 1, 1, 2, 2, 3, 3, 4, 4, 5`).

In the full game, keys are not free pickups. Opening a chest pauses the maze and launches a Rhythm Challenge (Module 2). Passing it (>= 60% hits) awards the key and a piece of lore connected to the story. Failing it triggers the Night Watch Penalty (Module 3) and alerts the Stalker to that exact chest tile once the maze resumes.

### Player Mechanics

- **Walk & Sprint:** Move with the Arrow Keys and hold `Shift` to sprint. Running drains a stamina bar (which refills when walking or standing still; hitting 0 causes temporary exhaustion until stamina recovers to 25%).
- **Spacebar Lures:** Press `Space` to drop a wind-up bell lure on your current tile. It rings for 5.0 seconds, drawing the Stalker to that tile and holding it there. Lure count scales from 3 (Levels 1-2) up to 7 (Levels 9-10).
- **Timer & Jumpscare:** Each level has a hard countdown timer (`MM:SS`). Running out of time or getting caught by the Stalker triggers a full-screen jumpscare and lets you retry the current level.

### Maze Generation

Randomized Prim's algorithm is used to generate each maze so every run is different. The grid starts filled with walls, carves from the top-left odd cell `(1, 1)`, and repeatedly connects random frontier cells 2 tiles away into a spanning tree with no isolated pockets. Prim's naturally creates lots of dead ends, which fits the horror theme well.

After Prim's finishes, 5% to 10% of dead-end interior walls are removed to create loops so the player actually has escape routes around a corridor-blocking monster. The locked exit is placed along the outer perimeter at the farthest reachable point from spawn, and compulsory chests are placed in dead ends and high-distance tiles away from spawn.

### Stalker / Monster Mechanics

The Stalker spawns in the bottom-right corner (opposite the player's top-left spawn) and navigates the grid using Breadth-First Search (BFS). In its default searching state, it picks random walkable tiles inside a ring around the player rather than targeting your exact tile. That BFS search radius tightens each level (from `5-12` tiles on Level 1 down to `1-3` tiles on Level 10), keeping the pressure up as the maze gets bigger. You can also hear its stereo-panned footsteps and a proximity heartbeat when it gets close.

There is a Debug Menu accessible with `Ctrl + D` to view the full maze top-down, inspect the Stalker's BFS path, vision cone, hearing rings, and search radius, adjust player speed, simulate a chest alert, pause the timer, or jump straight to any level (1-10).

The Stalker evaluates its 4 primary states every frame in strict priority order:

1. **LURE (Highest Priority, 5s Sound Active):** Triggered when a lure is placed with `Spacebar`. Even if the Stalker is chasing you or alerted by a failed chest, `LURE` takes precedence. While a lure is active, the monster skips past you even if you are in its path, uses BFS to reach the lure's exact tile, and stays there for the full 5 seconds before transitioning back.
2. **LINE OF SIGHT (CHASE) / ALERTED:**
   - **Line of Sight (Chase):** The Stalker has a 130-degree forward vision cone. If you walk quietly behind it outside 2.5 tiles, it will not snap around, letting you use stealth. Getting within 2.5 tiles behind it (or sprinting within 4.2 tiles, since running is louder) startles it into `CHASE`. Once chasing, it follows you via BFS until you both break line of sight and move outside its chase-break radius.
   - **Alerted (Failed Rhythm < 60%):** Losing a rhythm challenge alerts the monster and sends it via BFS to the exact tile of the failed chest once the maze resumes (still yielding to a `Spacebar` lure if dropped immediately).
3. **SEARCHING (Default State):** When no lure is active, no chase is ongoing, and no chest alert is pending, the monster patrols random walkable tiles inside its current level's search ring around the player using BFS.
4. **JUMPSCARE (Capture):** If the monster collides with the player (and no lure is distracting it), gameplay freezes and triggers the jumpscare sequence with a retry screen.

### How the code is organized

- **`main.cpp` (project root):** Sets up the shared Raylib window and audio device, draws the pitch-black Main Menu, reads and writes `level.json`, and connects the Maze, Rhythm, Penalty, and Tutorial screens together using callbacks. Menu settings and colors are grouped at the top of the file.
- **`tutorial.cpp` & `ui_fonts.hpp`:** Draws the 3-page visual tutorial (`RunTutorialScreen()`) and loads the shared serif/sans fonts.
- **`maze/` (grouped into subfolders like `penalty/`):**
  - **`maze/app/main.cpp`:** Thin standalone launcher for `make run maze`.
  - **`maze/core/config.hpp` & `maze/core/internal.hpp`:** Central gameplay constants (speeds, stamina, lantern, volumes, decor chances, lore notes) and shared structs/helpers.
  - **`maze/levels.hpp`:** `getLevelConfig(level)` calculates each level's odd grid dimensions (`15x21` to `33x39`), chest count (`level / 2`), lure count, countdown timer, monster speeds, and shrinking BFS search radii for Levels 1 to 10.
  - **`maze/maze.hpp` & `maze/world/maze.cpp`:** Holds the 2D `Cell` grid (`WALL`, `FLOOR`, `CHEST`, `EXIT`), runs Randomized Prim's generation, carves the 5%-10% post-generation loops (`addDeadEndLoops()`), computes BFS distances, and places the outer-perimeter exit and compulsory chests.
  - **`maze/world/decor.cpp`:** Procedurally places and draws torches, chains, cobwebs, blood stains, bones, puddles, and floor cracks.
  - **`maze/resources/assets.cpp`:** Loads and unloads maze sprites, sounds, ambience, and the procedural lantern darkness mask, plus stereo-panned footsteps.
  - **`maze/gameplay/physics.cpp`:** Handles tile-edge collision with corner sliding (`moveAndCollide()`), stamina/exhaustion, walk/run animation, and chest/exit tile triggers.
  - **`maze/render/render.cpp`:** Draws maze tiles, active lures, player/monster sprites, the lantern darkness overlay, jumpscares, and end-of-level screens.
  - **`maze/ui/hud.cpp` & `maze/ui/debug.cpp`:** Draws the in-game HUD, status banners, Pause Menu, and `Ctrl+D` Debug Mode sidebar/overlays.
  - **`maze/loop/section.cpp`:** Runs `RunMazeSection()` for the main maze gameplay loop, camera tracking, lures, and timer.
- **`monster/monster.hpp` & `monster/monster.cpp`:** Implements `computeBfsPath()` for shortest-path grid navigation, `canDetectPlayer()` for the 130-degree vision cone plus close/sprint hearing checks, and `update()` for the priority state machine and directional walk animation.

## PENALTY Game (Made by Ahmad Hamza)

First-person Night Watch survival defense mode (`penalty/penalty.hpp`, `penalty/penalty.cpp`, and standalone launcher `penalty/main.cpp`). Currently wired into the main game when failing a chest rhythm challenge (and testable from Debug Mode or `make run penalty`), with balancing still being tuned.

### WORK IN PROGRESS: CONFESSOR MODULE

After each level, the "Confessor", a character who acts as the narrator of the story, appears before the player and asks them to recount and confess their "sins" (the lore pieces collected) in the right order. Failing to do so sends you into the Penalty game (Module 3), where you have to survive a night in the dark bedroom checking hallways, the closet, and the bed with only a burst-flash flashlight to repel intruders until 6:00 AM. After surviving, the player learns the right sequence of events and moves on to the next level.

## Rhythm Challenge (Made by Muhammad Asad Rehman)

### What the game is

This is a 90-second, four-lane rhythm game made with Raylib. Skulls fall toward the player; press the matching lane key near the hit line to strike them. The level has two 45-second sections, and the chart gets quicker as the ritual goes on. Lanes are randomized, with occasional paired notes later in the level.

### Starting and playing

- On the standalone title screen, press any key or click **Begin the Ritual** (when launched from a chest in the Maze, the ritual starts directly).
- Use **D, F, J, K** or their alternatives **1, 2, 3, 4**, from left lane to right lane.
- Press when a skull is within 3 inches of the hit line. The game uses monitor dimensions to estimate inches; if those are unavailable, it uses a 96-PPI estimate.
- A skull that passes the hit area counts as a miss. Pressing the wrong lane while a skull is in range also misses it. A press with no nearby skull shows **OFF BEAT**.

### Scoring and survival

Points depend on how close the skull is to the hit line:

| Distance | Result |
| --- | --- |
| Up to 0.1 in | 5 points - **AMAZING** |
| More than 0.1 to 1 in | 3 points - **PERFECT** |
| More than 1 to 2 in | 2 points - **GREAT** |
| More than 2 to 3 in | 1 point - **GOOD** |

The `notePerfect.mp3` sound plays for a 3-point **PERFECT** hit. You need to hit at least 60% of all notes to survive. If that becomes impossible, the ritual fails immediately; otherwise, the result is shown when the 90-second level ends and all notes have been resolved. The HUD shows the timer, hits, misses, goal, score, and combo.

### How the code is organized

The rhythm logic lives in `rythm/rythm.cpp` (`RunRhythmSection()`), with `rythm/main.cpp` acting as the standalone window wrapper. It loads its art and sounds, runs the active screen one frame at a time, and returns the win/fail outcome back to the caller.

- **Game screens:** A state remembers which screen is active: `TITLE` waits to start, `PLAYING` runs the rhythm game, `WIN` shows success, and `SCARE` shows the failure effect. Each frame updates and draws the active screen.
- **`BuildChart()`:** Makes the list of skulls for a new game, choosing their lanes and arrival times.
- **`startGame()`:** Resets the timer, score, misses, notes, and monster, then starts the music.
- **Playing a note:** The game checks the pressed key against nearby skulls. A matching lane resolves the skull as a hit and awards points based on distance; a wrong lane or a skull that passes the hit area registers a miss.
- **`registerMiss()` and `failGame()`:** `registerMiss()` counts misses and schedules the monster's steps. If the hit goal can no longer be met, `failGame()` stops the music, plays the scare sound, and switches to the failure screen.
- **Monster helpers:** `UpdateThreatBlood()` moves and creates blood drops. `DrawMonsterThreat()` draws the chained monster beside the lanes, while it advances between its step targets.
- **Finishing:** The game checks whether enough notes remain to reach the 60% goal. It shows the win screen when the level ends successfully, or the scare screen when failure becomes unavoidable. Both screens finish after their short display time.
- **Cleanup:** Before returning, `RunRhythmSection()` releases all of its loaded images, sounds, and music.

### The monster and endings

As misses accumulate, the monster takes six slow steps in the space to the right of the lanes. The steps are paced across the number of misses allowed by the survival goal. Chain rattling and falling blood accompany its movement; it grows and moves forward from the door without covering the lanes. When the ritual fails, the original full-screen monster scare and sound play for 2.4 seconds. After a successful level, the win screen appears for 2 seconds.

### Assets and running

The `rythm/assests` folder contains the title and gameplay backgrounds, door and monster artwork, and game audio. The project also uses shared artwork from the repository's `maze/assets/`, `assets/`, and `monster/assets/` folders relative to the project root. `piano.png` and `musicholder-knife-stab-pull-260276.mp3` are present in `rythm/assests` but are not currently used by this game.

From the project root, build and run the standalone Rhythm module on Windows with:

```powershell
mingw32-make rythm_game.exe
.\rythm_game.exe
```

(Or use `make run rythm` on macOS / `mingw32-make run rythm` on Windows, or `make run` for the full connected game. The build requires a C++17 compiler and Raylib.)
