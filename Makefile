CXX := clang++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -I/opt/homebrew/include -Imaze
LDFLAGS := -L/opt/homebrew/lib -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo

TARGET := rythm_hell
SRCS := src/main.cpp maze/maze.cpp

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRCS) maze/maze.hpp
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
