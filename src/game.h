/*
 * game.h - The Game struct holds ALL game state.
 *
 * The project uses no global variables: main() creates one Game with
 * malloc() and every function receives a pointer to it.
 *
 * Module overview:
 *   game.c      lifecycle (create / destroy) and per-frame screen dispatch
 *   screens.c   map size input screen and the New Game / Quit prompt
 *   gameplay.c  rules while playing: steps, collisions, food, win / lose
 *   draw.c      drawing of the board, snake and HUD
 *   map.c       the grid (malloc'd), snake.c the snake (malloc'd ring buffer)
 *   spawn.c     random placement with rand()
 *   audio.c     real-time music synthesizer + sound effects
 *   rhythm.c    beat clock and timing judgement
 *   booster.c   Speed Booster, Size Reducer, Extra Life
 *   effects.c   particles and screen shake
 *   storage.c   high score file / browser storage
 *   ui_text.c   text drawing with a TrueType font
 *   lighting.c  glow, light and shadows
 *   sprites.c   drawings of food, obstacles and the lizard head
 *   theme.c     board colors and obstacle type of each level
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
#include "audio.h"
#include "rhythm.h"
#include "booster.h"
#include "effects.h"
#include "ui_text.h"
#include "lighting.h"

/* Which screen the game is currently showing. */
typedef enum {
    SCREEN_MAP_INPUT = 0,   /* player types the map width and height */
    SCREEN_PLAYING,
    SCREEN_PAUSED,          /* P or ESC while playing */
    SCREEN_GAME_OVER,       /* end-of-round prompt after losing */
    SCREEN_WIN,             /* end-of-round prompt after winning */
    SCREEN_GOODBYE          /* web only: shown after choosing Quit */
} GameScreen;

/* What the snake hit (shown on the game over screen). */
typedef enum {
    CRASH_NONE = 0,
    CRASH_WALL,
    CRASH_OBSTACLE,
    CRASH_SELF
} CrashCause;

/* Game mode, chosen on the map screen (M) or in the end-of-round menu. */
typedef enum {
    MODE_NORMAL = 0,    /* clear every level to win; tempo capped at MAX_BPM */
    MODE_INFINITE,      /* no last level, +BPM_PER_LEVEL per level, no cap */
    MODE_HARDCORE,      /* no last level, +HARDCORE_BPM_PER_LEVEL per level */
    MODE_COUNT
} GameMode;

#define MAP_INPUT_DIGITS 2  /* sizes are 5..40, so two digits are enough */

/* State of the map size input screen. */
typedef struct {
    char text[2][MAP_INPUT_DIGITS + 1]; /* [0] = width, [1] = height, as typed */
    int active;                         /* which field has the cursor (0 or 1) */
    bool replaceOnType;                 /* next digit replaces the old value */
    char error[64];                     /* message to show ("" = none) */
} MapInput;

typedef struct {
    GameScreen screen;  /* current screen */
    Map map;            /* the grid (cells allocated with malloc) */
    Snake snake;        /* the snake (body allocated with malloc) */
    Audio audio;        /* music synthesizer and sound effects */
    Rhythm rhythm;      /* beat clock, judgement, combo */
    Boosters boosters;  /* active booster effects and extra lives */
    Effects fx;         /* particles and screen shake */
    UiText text;        /* fonts for all text on screen */
    Lighting light;     /* light map and glow map (off-screen textures) */

    /* Menus */
    MapInput mapInput;  /* map size input screen */
    int menuSelection;  /* end-of-round prompt: 0 New Game, 1 Infinite, 2 Hard Core, 3 Quit */
    GameMode mode;      /* Normal, Infinite Version or Hard Core */
    int pauseSelection; /* pause menu: 0 = Resume, 1 = Restart, 2 = Main Menu */
    bool quitRequested; /* set by "Quit" on desktop to leave the main loop */
    bool showDebug;     /* F3: show clock / audio diagnostics */

    /* Progress of the current round */
    int foodEaten;      /* food eaten this round */
    int levelsToWin;    /* levels to clear for a win (depends on map size); 0 = infinite */
    int foodTarget;     /* food needed to win = levelsToWin * FOOD_PER_LEVEL; 0 = infinite */
    int score;
    int highScore;      /* best score ever (saved by storage.c) */
    bool newHighScore;  /* this round beat the old high score */
    int level;          /* starts at 1; higher level = faster music */
    double levelUpBeat; /* beat of the last level-up (for the banner) */
    double eatBeat;     /* beat when food was last eaten (for the bite animation) */
    Judgement lastJudgement;   /* last PERFECT / GOOD / MISS, for display */
    double lastJudgementBeat;
    long lastHalfBeat;  /* last half-beat the step scheduler handled */
    double lastStepBeat;    /* beat of the last snake step (for smooth movement) */
    float lastStepDuration; /* beats per step at that time: 1, or 0.5 with speed */
    bool lastStepGrew;      /* the last step ate food (the tail did not move) */

    /* Collision grace (see COLLISION_GRACE_MS) and crash display */
    bool crashPending;        /* the next step would crash; waiting for a turn */
    double crashDeadlineBeat; /* if no safe turn by this beat, the crash happens */
    long crashHalfBeat;       /* half beat of the step that is waiting */
    CrashCause crashCause;    /* what was hit last (CRASH_NONE = nothing yet) */
    GridPos crashCell;        /* the cell that was hit (may be outside the map) */
    double crashBeat;         /* when it was hit (for the flash) */
    double roundEndTime;      /* GetTime() when the round ended (menu input delay) */

    /* Layout, recomputed whenever the map size changes */
    int cellSize;       /* size of one grid cell in pixels */
    Vector2 boardOrigin;/* top-left pixel of the board on screen */
} Game;

/* True in the modes without a last level (Infinite Version, Hard Core). */
static inline bool GameIsEndless(const Game *game)
{
    return game->mode != MODE_NORMAL;
}

/* Short name of a mode for the HUD and menus ("INFINITE", ...). */
static inline const char *GameModeName(GameMode mode)
{
    if (mode == MODE_INFINITE) return "INFINITE";
    if (mode == MODE_HARDCORE) return "HARD CORE";
    return "NORMAL";
}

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
