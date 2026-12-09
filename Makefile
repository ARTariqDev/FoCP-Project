# Cross-platform Makefile for Rythm Hell (Windows / macOS / Linux)
# Optional override on Windows if raylib is in a custom folder:
#   make RAYLIB_PATH=C:/raylib/raylib/src

SRCS := src/main.cpp maze/maze.cpp
DEPS := $(SRCS) maze/maze.hpp
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -Imaze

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
    ifeq ($(origin CXX), default)
        ifneq ($(wildcard C:/raylib/w64devkit/bin/g++.exe),)
            CXX := C:/raylib/w64devkit/bin/g++.exe
        else
            CXX := g++
        endif
    endif
    TARGET := rythm_hell.exe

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
        RUN_CMD := ./$(TARGET)
        CLEAN_CMD := rm -f $(TARGET)
    else
        RUN_CMD := .\$(TARGET)
        CLEAN_CMD := if exist $(TARGET) del /Q $(TARGET)
    endif
else ifeq ($(PLATFORM),macOS)
    ifeq ($(origin CXX), default)
        CXX := clang++
    endif
    TARGET := rythm_hell
    BREW_PREFIX := $(shell brew --prefix 2>/dev/null || echo /opt/homebrew)
    CXXFLAGS += -I$(BREW_PREFIX)/include
    LDFLAGS := -L$(BREW_PREFIX)/lib -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
    RUN_CMD := ./$(TARGET)
    CLEAN_CMD := rm -f $(TARGET)
else
    ifeq ($(origin CXX), default)
        CXX := g++
    endif
    TARGET := rythm_hell
    LDFLAGS := -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    RUN_CMD := ./$(TARGET)
    CLEAN_CMD := rm -f $(TARGET)
endif

.PHONY: all run clean info

all: $(TARGET)

$(TARGET): $(DEPS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	$(RUN_CMD)

clean:
	$(CLEAN_CMD)

info:
	@echo "Platform: $(PLATFORM)"
	@echo "Compiler: $(CXX)"
	@echo "Target:   $(TARGET)"
	@echo "CXXFLAGS: $(CXXFLAGS)"
	@echo "LDFLAGS:  $(LDFLAGS)"
