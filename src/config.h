/*
 * config.h - Every tunable value of Rhythm Snake lives in this file.
 *
 * Keeping all "magic numbers" here makes them easy to find and change
 * (for example during the live change in the code walkthrough video):
 * edit a value, recompile, and run the game again.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling for desktop and web and running both builds.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---------- Window ---------- */
#define SCREEN_WIDTH   960      /* window width in pixels  */
#define SCREEN_HEIGHT  720      /* window height in pixels */
#define TARGET_FPS     60       /* frames drawn per second */
#define WINDOW_TITLE   "Rhythm Snake"

/* ---------- Map size limits (assignment: each side must be >= 5) ---------- */
#define MAP_MIN_SIZE        5   /* smallest allowed width / height  */
#define MAP_MAX_SIZE        40  /* largest size that still fits the window */
#define DEFAULT_MAP_WIDTH   20  /* pre-filled values on the map input screen */
#define DEFAULT_MAP_HEIGHT  15

/* ---------- Board layout ---------- */
#define BOARD_MARGIN   30       /* empty space (pixels) around the board */
#define HUD_HEIGHT     80       /* space reserved at the top for score etc. */
#define FOOTER_HEIGHT  50       /* space reserved at the bottom (beat bar) */

/* ---------- Snake ---------- */
#define SNAKE_START_LENGTH  3     /* segments at the start of a round (must fit in a 5-wide map) */
#define SNAKE_STEP_SECONDS  0.15f /* seconds between two steps (temporary: will follow the music beat) */

/* ---------- Food and win condition ---------- */
/* The player wins after eating `target` pieces of food, where
 * target = (map cells / WIN_CELLS_PER_FOOD), limited to [WIN_FOOD_MIN, WIN_FOOD_MAX].
 * e.g. 5 x 5 -> 5 food, 10 x 10 -> 6 food, 20 x 15 -> 20 food. */
#define WIN_CELLS_PER_FOOD  15
#define WIN_FOOD_MIN        5
#define WIN_FOOD_MAX        20
#define BOOSTER_FOOD_CHANCE 30    /* % chance that new food is booster food */

/* ---------- Obstacles ---------- */
#define OBSTACLE_PERCENT        4 /* % of map cells that start as obstacles (5 x 5 -> 1) */
#define OBSTACLE_SAFE_DISTANCE  3 /* no obstacle this close (in cells) to the snake's head */

#endif /* CONFIG_H */
