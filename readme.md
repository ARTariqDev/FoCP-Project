# Running the games with Make

Run these commands from the FoCP-Project directory. The supported game names are
`maze` and `rythm`; `run` builds the selected game if needed, then launches it.

## macOS

Install the Xcode Command Line Tools and Raylib if they are not already installed:

```sh
xcode-select --install
brew install raylib
```

Run either game:

```sh
make run maze
make run rythm
```

To build both games without launching them, run `make all`. To remove the
generated executables, run `make clean`.

## Windows

Install the Raylib Windows package (the default setup is `C:\raylib`) and make
sure MinGW's `mingw32-make` is available in PowerShell. Run either game:

```powershell
mingw32-make run maze
mingw32-make run rythm
```

To build both games without launching them, run `mingw32-make all`. To remove
the generated executables, run `mingw32-make clean`.

If Raylib is installed in a different location, pass its `src` directory as
`RAYLIB_PATH`, for example:

```powershell
mingw32-make RAYLIB_PATH=C:/raylib/raylib/src run rythm
```