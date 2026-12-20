# Cross-platform Makefile for Rythm Hell (Windows / macOS / Linux)
# Run the full unified game (Main Menu + Maze + Rhythm + Penalty):
#   make run                 (macOS/Linux)
#   mingw32-make run         (Windows)
# Run an individual standalone module:
#   make run maze  |  make run rythm  |  make run penalty
# Optional override on Windows if raylib is in a custom folder:
#   mingw32-make RAYLIB_PATH=C:/raylib/raylib/src run

CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -I. -Icommon -Imaze -Imonster -Ipenalty -Irythm -Iconfessor -Idebug -Ithird_party
GAMES := game maze rythm penalty
GAME := $(word 2,$(MAKECMDGOALS))

ifneq ($(filter run,$(MAKECMDGOALS)),)
    ifeq ($(GAME),)
        GAME := game
    else ifeq ($(filter $(GAME),$(GAMES)),)
        $(error Usage: make run [game|maze|rythm|penalty])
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

.PHONY: all run clean info game maze rythm penalty

MAIN_TARGET := rythm_hell$(EXEEXT)
MAZE_TARGET := maze_game$(EXEEXT)
RYTHM_TARGET := rythm_game$(EXEEXT)
PENALTY_TARGET := penalty_game$(EXEEXT)
MAZE_SRCS := $(wildcard maze/core/*.cpp maze/resources/*.cpp maze/world/*.cpp maze/gameplay/*.cpp maze/loop/*.cpp maze/render/*.cpp maze/ui/*.cpp)
MAZE_HDRS := maze/maze_section.hpp maze/maze.hpp maze/levels.hpp maze/core/config.hpp maze/core/internal.hpp maze/resources/assets.hpp maze/world/decor.hpp maze/gameplay/physics.hpp maze/render/render.hpp maze/ui/hud.hpp maze/ui/debug.hpp
PENALTY_SRCS := $(wildcard penalty/core/*.cpp penalty/resources/*.cpp penalty/world/*.cpp penalty/gameplay/*.cpp penalty/loop/*.cpp penalty/lighting/*.cpp penalty/ui/*.cpp penalty/screens/*.cpp)
PENALTY_HDRS := penalty/penalty.hpp penalty/internal.hpp penalty/constants/constants.hpp
CONFESSOR_SRCS := confessor/lore.cpp confessor/notes_save.cpp confessor/confessor.cpp
CONFESSOR_HDRS := confessor/lore.hpp confessor/notes_save.hpp confessor/confessor.hpp confessor/dialogues.hpp third_party/json.hpp common/helpers.hpp
DEBUG_SRCS := debug/raygui_impl.cpp debug/rythm_debug.cpp debug/penalty_debug.cpp debug/confessor_debug.cpp
DEBUG_HDRS := debug/debug_ui.hpp debug/rythm_debug.hpp debug/penalty_debug.hpp debug/confessor_debug.hpp third_party/raygui.h

ifeq ($(GAME),maze)
    GAME_TARGET := $(MAZE_TARGET)
else ifeq ($(GAME),rythm)
    GAME_TARGET := $(RYTHM_TARGET)
else ifeq ($(GAME),penalty)
    GAME_TARGET := $(PENALTY_TARGET)
else
    GAME_TARGET := $(MAIN_TARGET)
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

all: $(MAIN_TARGET) $(MAZE_TARGET) $(RYTHM_TARGET) $(PENALTY_TARGET)

$(MAIN_TARGET): main.cpp tutorial.cpp tutorial.hpp ui_fonts.hpp $(MAZE_SRCS) $(MAZE_HDRS) monster/monster.cpp monster/monster.hpp rythm/rythm.cpp rythm/rythm.hpp $(PENALTY_SRCS) $(PENALTY_HDRS) $(CONFESSOR_SRCS) $(CONFESSOR_HDRS) $(DEBUG_SRCS) $(DEBUG_HDRS)
	$(CXX) $(CXXFLAGS) main.cpp tutorial.cpp $(MAZE_SRCS) monster/monster.cpp rythm/rythm.cpp $(PENALTY_SRCS) $(CONFESSOR_SRCS) $(DEBUG_SRCS) -o $@ $(LDFLAGS)

$(MAZE_TARGET): maze/app/main.cpp ui_fonts.hpp common/helpers.hpp $(MAZE_SRCS) $(MAZE_HDRS) monster/monster.cpp monster/monster.hpp rythm/rythm.cpp rythm/rythm.hpp debug/raygui_impl.cpp debug/rythm_debug.cpp debug/rythm_debug.hpp debug/debug_ui.hpp third_party/raygui.h third_party/json.hpp
	$(CXX) $(CXXFLAGS) maze/app/main.cpp $(MAZE_SRCS) monster/monster.cpp rythm/rythm.cpp debug/raygui_impl.cpp debug/rythm_debug.cpp -o $@ $(LDFLAGS)

$(RYTHM_TARGET): rythm/main.cpp rythm/rythm.cpp rythm/rythm.hpp common/helpers.hpp debug/raygui_impl.cpp debug/rythm_debug.cpp debug/rythm_debug.hpp debug/debug_ui.hpp third_party/raygui.h
	$(CXX) $(CXXFLAGS) rythm/main.cpp rythm/rythm.cpp debug/raygui_impl.cpp debug/rythm_debug.cpp -o $@ $(LDFLAGS)

$(PENALTY_TARGET): penalty/app/main.cpp ui_fonts.hpp common/helpers.hpp $(PENALTY_SRCS) $(PENALTY_HDRS) debug/raygui_impl.cpp debug/penalty_debug.cpp debug/penalty_debug.hpp debug/debug_ui.hpp third_party/raygui.h
	$(CXX) $(CXXFLAGS) penalty/app/main.cpp $(PENALTY_SRCS) debug/raygui_impl.cpp debug/penalty_debug.cpp -o $@ $(LDFLAGS)

run: $(GAME_TARGET)
	$(RUN_CMD)

clean:
ifeq ($(PLATFORM),Windows)
    ifneq ($(MSYSTEM)$(wildcard $(SHELL)),)
	rm -f $(MAIN_TARGET) $(MAZE_TARGET) $(RYTHM_TARGET) $(PENALTY_TARGET)
    else
	if exist $(MAIN_TARGET) del /Q $(MAIN_TARGET)
	if exist $(MAZE_TARGET) del /Q $(MAZE_TARGET)
	if exist $(RYTHM_TARGET) del /Q $(RYTHM_TARGET)
	if exist $(PENALTY_TARGET) del /Q $(PENALTY_TARGET)
    endif
else
	rm -f $(MAIN_TARGET) $(MAZE_TARGET) $(RYTHM_TARGET) $(PENALTY_TARGET)
endif

info:
	@echo "Platform: $(PLATFORM)"
	@echo "Compiler: $(CXX)"
	@echo "Targets:  $(MAIN_TARGET) $(MAZE_TARGET) $(RYTHM_TARGET) $(PENALTY_TARGET)"
	@echo "CXXFLAGS: $(CXXFLAGS)"
	@echo "LDFLAGS:  $(LDFLAGS)"

game maze rythm penalty:
