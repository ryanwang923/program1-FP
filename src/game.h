/*
 * game.h - The Game struct holds ALL game state.
 *
 * The project uses no global variables: main() creates one Game with
 * malloc() and every function receives a pointer to it.
 *
 * Module overview:
 *   game.c      lifecycle (create / destroy) and per-frame screen dispatch
 *   gameplay.c  rules while playing: steps, collisions, food, win / lose
 *   draw.c      drawing of the board, snake and HUD
 *   map.c       the grid (malloc'd), snake.c the snake (malloc'd ring buffer)
 *   spawn.c     random placement with rand()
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

/* Which screen the game is currently showing. */
typedef enum {
    SCREEN_PLAYING = 0,
    SCREEN_GAME_OVER,
    SCREEN_WIN
} GameScreen;

typedef struct {
    GameScreen screen;  /* current screen */
    Map map;            /* the grid (cells allocated with malloc) */
    Snake snake;        /* the snake (body allocated with malloc) */

    /* Progress of the current round */
    int foodEaten;      /* food eaten this round */
    int foodTarget;     /* food needed to win (depends on map size) */
    float stepTimer;    /* seconds since the snake's last step */

    /* Layout, recomputed whenever the map size changes */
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
