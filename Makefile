# Makefile - Desktop build of Rhythm Snake (Windows, MSYS2 UCRT64 gcc + raylib)
#
# Usage (PowerShell, in the project folder):
#   mingw32-make          build build/rhythm_snake.exe
#   mingw32-make run      build and start the game
#   mingw32-make clean    delete the build folder
#
# Requires: MSYS2 with mingw-w64-ucrt-x86_64-gcc and mingw-w64-ucrt-x86_64-raylib,
#           and C:\msys64\ucrt64\bin on PATH.
#
# AI disclosure: drafted with Claude (Anthropic); checked by building and running.

CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -O2
LDLIBS  = -lraylib -lopengl32 -lgdi32 -lwinmm

SRC     = $(wildcard src/*.c)
HEADERS = $(wildcard src/*.h)
OUT     = build/rhythm_snake.exe

all: $(OUT)

# Rebuild whenever any .c or .h file changes.
$(OUT): $(SRC) $(HEADERS) | build
	$(CC) $(CFLAGS) $(SRC) -o $(OUT) $(LDLIBS)

# Create the output folder only if it does not exist yet.
build:
	mkdir build

run: $(OUT)
	./$(OUT)

# Automated logic tests (no window needed). Only the modules that do not
# use raylib are linked in.
TEST_SRC = tests/test_logic.c src/map.c src/snake.c src/spawn.c src/rhythm.c src/booster.c
TEST_OUT = build/test_logic.exe

test: $(TEST_SRC) $(HEADERS) | build
	$(CC) $(CFLAGS) $(TEST_SRC) -o $(TEST_OUT)
	./$(TEST_OUT)

clean:
	-rmdir /s /q build

.PHONY: all run test clean
