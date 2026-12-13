# Running the games with Make

Run these commands from the FoCP-Project directory. The supported game names are
`maze`, `rythm`, and `penalty`; `run` builds the selected game if needed, then launches it.

## macOS

Install the Xcode Command Line Tools and Raylib if they are not already installed:

```sh
xcode-select --install
brew install raylib
```

Run any game:

```sh
make run maze
make run rythm
make run penalty
```

To build all games without launching them, run `make all`. To remove the
generated executables, run `make clean`.

## Windows

Install the Raylib Windows package (the default setup is `C:\raylib`) and make
sure MinGW's `mingw32-make` is available in PowerShell. Run any game:

```powershell
mingw32-make run maze
mingw32-make run rythm
mingw32-make run penalty
```

To build all games without launching them, run `mingw32-make all`. To remove
the generated executables, run `mingw32-make clean`.

If Raylib is installed in a different location, pass its `src` directory as
`RAYLIB_PATH`, for example:

```powershell
mingw32-make RAYLIB_PATH=C:/raylib/raylib/src run rythm
```

## Rhythm game

The rhythm game has one 90-second level with two increasingly fast 45-second
sections. Start from the title screen with a click, `Enter`, or `Space`; use
`D`, `F`, `J`, and `K` for the four lanes. Notes remain hittable until they
leave the playfield, perfect hits are worth three score points, and at least
60% of the notes must be hit to survive. Its art and sound files are loaded from
`assets/`, `maze/assets/`, `monster/assets/`, and `rythm/assests/` relative to
the project root.