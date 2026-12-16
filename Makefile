# Cross-platform Makefile for Rythm Hell (Windows / macOS / Linux)
# Run a game with: mingw32-make run maze, mingw32-make run rythm, or mingw32-make run penalty
# Optional override on Windows if raylib is in a custom folder:
#   make RAYLIB_PATH=C:/raylib/raylib/src

CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -Imaze -Imonster -Ipenalty
GAMES := maze rythm penalty
GAME := $(word 2,$(MAKECMDGOALS))

ifneq ($(filter run,$(MAKECMDGOALS)),)
    ifeq ($(filter $(GAME),$(GAMES)),)
        $(error Usage: mingw32-make run <maze|rythm|penalty>)
    endif
endif

ifeq ($(OS),Windows_NT)
    PLATFORM := Windows
else
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S),Darwin)
        PLATFORM := macOS
    else
        PLATFORM := Linux
    endif
endif

ifeq ($(PLATFORM),Windows)
    EXEEXT := .exe
    ifeq ($(origin CXX), default)
        ifneq ($(wildcard C:/raylib/w64devkit/bin/g++.exe),)
            CXX := C:/raylib/w64devkit/bin/g++.exe
        else
            CXX := g++
        endif
    endif
    ifdef RAYLIB_PATH
        CXXFLAGS += -I$(RAYLIB_PATH)/include -I$(RAYLIB_PATH)/src -I$(RAYLIB_PATH)
        LDFLAGS_PATH := -L$(RAYLIB_PATH)/lib -L$(RAYLIB_PATH)/src -L$(RAYLIB_PATH)
    else ifneq ($(wildcard C:/raylib/raylib/src/raylib.h),)
        CXXFLAGS += -IC:/raylib/raylib/src
        LDFLAGS_PATH := -LC:/raylib/raylib/src
    else
        LDFLAGS_PATH :=
    endif

    LDFLAGS := $(LDFLAGS_PATH) -lraylib -lopengl32 -lgdi32 -lwinmm

    ifneq ($(MSYSTEM)$(wildcard $(SHELL)),)
        WINDOWS_RUN_STYLE := POSIX
    endif
else ifeq ($(PLATFORM),macOS)
    EXEEXT :=
    ifeq ($(origin CXX), default)
        CXX := clang++
    endif
    BREW_PREFIX := $(shell brew --prefix 2>/dev/null || echo /opt/homebrew)
    CXXFLAGS += -I$(BREW_PREFIX)/include
    LDFLAGS := -L$(BREW_PREFIX)/lib -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
else
    EXEEXT :=
    ifeq ($(origin CXX), default)
        CXX := g++
    endif
    LDFLAGS := -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

.PHONY: all run clean info maze rythm penalty

MAZE_TARGET := maze_game$(EXEEXT)
RYTHM_TARGET := rythm_game$(EXEEXT)
PENALTY_TARGET := penalty_game$(EXEEXT)

ifeq ($(GAME),maze)
    GAME_TARGET := $(MAZE_TARGET)
else ifeq ($(GAME),rythm)
    GAME_TARGET := $(RYTHM_TARGET)
else ifeq ($(GAME),penalty)
    GAME_TARGET := $(PENALTY_TARGET)
endif

ifeq ($(PLATFORM),Windows)
    ifeq ($(WINDOWS_RUN_STYLE),POSIX)
        RUN_CMD := ./$(GAME_TARGET)
    else
        RUN_CMD := .\$(GAME_TARGET)
    endif
else
    RUN_CMD := ./$(GAME_TARGET)
endif

all: $(MAZE_TARGET) $(RYTHM_TARGET) $(PENALTY_TARGET)

$(MAZE_TARGET): maze/main.cpp maze/maze.cpp maze/maze.hpp maze/levels.hpp monster/monster.cpp monster/monster.hpp
	$(CXX) $(CXXFLAGS) maze/main.cpp maze/maze.cpp monster/monster.cpp -o $@ $(LDFLAGS)

$(RYTHM_TARGET): rythm/main.cpp rythm/assests/screenwindow.jpeg rythm/assests/notePerfect.mp3 rythm/assests/monster_sheet.png rythm/assests/creepydoorwithmonster.png
	$(CXX) $(CXXFLAGS) rythm/main.cpp -o $@ $(LDFLAGS)

$(PENALTY_TARGET): penalty/main.cpp penalty/penalty.cpp penalty/penalty.hpp
	$(CXX) $(CXXFLAGS) penalty/main.cpp penalty/penalty.cpp -o $@ $(LDFLAGS)

run: $(GAME_TARGET)
	$(RUN_CMD)

clean:
ifeq ($(PLATFORM),Windows)
    ifneq ($(MSYSTEM)$(wildcard $(SHELL)),)
	rm -f $(MAZE_TARGET) $(RYTHM_TARGET) $(PENALTY_TARGET)
    else
	if exist $(MAZE_TARGET) del /Q $(MAZE_TARGET)
	if exist $(RYTHM_TARGET) del /Q $(RYTHM_TARGET)
	if exist $(PENALTY_TARGET) del /Q $(PENALTY_TARGET)
    endif
else
	rm -f $(MAZE_TARGET) $(RYTHM_TARGET) $(PENALTY_TARGET)
endif

info:
	@echo "Platform: $(PLATFORM)"
	@echo "Compiler: $(CXX)"
	@echo "Targets:  $(MAZE_TARGET) $(RYTHM_TARGET) $(PENALTY_TARGET)"
	@echo "CXXFLAGS: $(CXXFLAGS)"
	@echo "LDFLAGS:  $(LDFLAGS)"

maze rythm penalty:
