# Rhythm Ritual

## What the game is

This is a four-lane rhythm game made with Raylib. Skulls fall toward the player; press the matching lane key near the hit line to strike them. The chart gets quicker both as the ritual goes on and at higher difficulty levels.

| Level | Duration | Difficulty |
| --- | ---: | --- |
| 1 | 15 seconds | Easiest |
| 2 | 30 seconds | Faster notes |
| 3 | 45 seconds | Faster notes |
| 4 and above | 60 seconds | Fastest notes |

Later levels shorten note flight time and increase note density. The fall speed also increases progressively within each level.

## Starting and playing

- On the title screen, press any key or click **Begin the Ritual**.
- When launched from a maze chest, the maze first shows a red pixel-art prompt; press **Enter** or **Space** to begin the assigned rhythm level.
- Use **D, F, J, K** or their alternatives **1, 2, 3, 4**, from left lane to right lane.
- Press when a skull is within 3 inches of the hit line. The game uses monitor dimensions to estimate inches; if those are unavailable, it uses a 96-PPI estimate.
- A skull that passes the hit area counts as a miss. Pressing the wrong lane while a skull is in range also misses it. A press with no nearby skull shows **OFF BEAT**.

## Scoring and survival

Points depend on how close the skull is to the hit line:

| Distance | Result |
| --- | --- |
| Up to 0.1 in | 5 points — **AMAZING** |
| More than 0.1 to 1 in | 3 points — **PERFECT** |
| More than 1 to 2 in | 2 points — **GREAT** |
| More than 2 to 3 in | 1 point — **GOOD** |

The `notePerfect.mp3` sound plays for a 3-point **PERFECT** hit. You need to hit at least 50% of all notes to survive. If that becomes impossible, the ritual fails immediately; otherwise, the result is shown when the level ends and all notes have been resolved. The HUD shows the timer, hits, misses, goal, score, and combo.

The title-screen debug panel includes level buttons for **L1 15s**, **L2 30s**, **L3 45s**, and **L4 60s** for testing each duration and difficulty.

## How the code is organized

The `main()` function is the game's controller. It sets up the window, loads the art and sounds, and then keeps running the game one frame at a time until it is time to close.

- **Game screens:** A state remembers which screen is active: `TITLE` waits to start, `PLAYING` runs the rhythm game, `WIN` shows success, and `SCARE` shows the failure effect. Each frame updates and draws the active screen.
- **`BuildChart()`:** Makes the list of skulls for a new game, choosing their lanes and arrival times.
- **`startGame()`:** Resets the timer, score, misses, notes, and monster, then starts the music.
- **Playing a note:** The game checks the pressed key against nearby skulls. A matching lane resolves the skull as a hit and awards points based on distance; a wrong lane or a skull that passes the hit area registers a miss.
- **`registerMiss()` and `failGame()`:** `registerMiss()` counts misses and schedules the monster's steps. If the hit goal can no longer be met, `failGame()` stops the music, plays the scare sound, and switches to the failure screen.
- **Monster helpers:** `UpdateThreatBlood()` moves and creates blood drops. `DrawMonsterThreat()` draws the chained monster beside the lanes, while it advances between its step targets.
- **Finishing:** The game checks whether enough notes remain to reach the 50% goal. It shows the win screen when the level ends successfully, or the scare screen when failure becomes unavoidable. Both screens close the game after their short display time.
- **Cleanup:** Before exiting, `main()` releases the loaded images, sounds, music, and window.

## The monster and endings

As misses accumulate, the monster takes six slow steps in the space to the right of the lanes. The steps are paced across the number of misses allowed by the survival goal. Chain rattling and falling blood accompany its movement; it grows and moves forward from the door without covering the lanes. When the ritual fails, the original full-screen monster scare and sound play, then the game closes after 2.4 seconds. After a successful level, the win screen appears for 2 seconds before closing.

## Assets and running

The `assests` folder contains the title and gameplay backgrounds, door and monster artwork, and game audio. The project also uses shared artwork from the repository's `maze`, `assets`, and `monster` folders. `piano.png` and `musicholder-knife-stab-pull-260276.mp3` are present in `assests` but are not currently used by this game.

From the project root, build and run with:

```powershell
mingw32-make rythm_game.exe
.\rythm_game.exe
```

The build requires a C++17 compiler and Raylib.
