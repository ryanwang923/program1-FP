/*
 * game.h - The Game struct holds ALL game state.
 *
 * The project uses no global variables: main() creates one Game with
 * malloc() and every function receives a pointer to it.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling for desktop and web and running both builds.
 */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include "raylib.h"
#include "map.h"
#include "snake.h"

/* Which screen the game is currently showing. More screens
 * (map size input, win, ...) are added in later steps. */
typedef enum {
    SCREEN_PLAYING = 0,
    SCREEN_GAME_OVER
} GameScreen;

typedef struct {
    GameScreen screen;  /* current screen */
    Map map;            /* the grid (cells allocated with malloc) */
    Snake snake;        /* the snake (body allocated with malloc) */
    float stepTimer;    /* seconds since the snake's last step */
    int cellSize;       /* size of one grid cell in pixels */
    Vector2 boardOrigin;/* top-left pixel of the board on screen */
} Game;

/* Opens the window and allocates the Game. Returns NULL on failure. */
Game *GameCreate(void);

/* Runs exactly one frame: update, then draw.
 * The argument is void* so it can be passed to
 * emscripten_set_main_loop_arg() in the web build. */
void GameRunFrame(void *arg);

/* True when the desktop window should close. */
bool GameShouldClose(const Game *game);

/* Frees everything GameCreate() allocated and closes the window. */
void GameDestroy(Game *game);

#endif /* GAME_H */
