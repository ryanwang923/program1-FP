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

/* ---------- Font (see ui_text.h) ---------- */
#define UI_FONT_FILE      "assets/fonts/LiberationSans-Bold.ttf"
#define UI_FONT_SMALL_PX  32    /* font loaded at this size for small text */
#define UI_FONT_LARGE_PX  96    /* ...and at this size for titles */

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
#define SNAKE_BODY_WIDTH    0.56f /* body width as a fraction of a cell (same along the whole body) */
#define MOUTH_BITE_BEATS    0.6f  /* length of the bite animation after eating, in beats */

/* ---------- Music and beat ---------- */
/* The snake takes ONE step per beat, so BPM is the snake's speed:
 * 100 BPM = 100 steps per minute. */
#define BASE_BPM            100.0f  /* tempo of level 1 */
#define COUNT_IN_BEATS      4       /* beats of count-in before the snake moves */
#define MUSIC_VOLUME        0.6f    /* 0.0 = silent, 1.0 = full */
#define AUDIO_SAMPLE_RATE   44100   /* samples per second */
/* Samples per stream buffer (2048 = ~46 ms). Two buffers are queued, so
 * the music keeps playing even if the game drops to ~15 frames per second. */
#define AUDIO_BUFFER_FRAMES 2048

/* Steps happen this many ms AFTER the beat, so a key pressed slightly
 * late (but still in the PERFECT window) still turns the snake on this beat. */
#define STEP_LATE_GRACE_MS  60.0f

/* Collision grace ("coyote time"): when the next step would crash, the
 * snake waits up to this long for a turn before the crash really happens.
 * A turn pressed a little too late can still save the snake. */
#define COLLISION_GRACE_MS  150.0f

/* Default calibration: how much later than computed the player hears the
 * music (speaker / browser delay). Adjustable in game with [ and ]. */
#if defined(PLATFORM_WEB)
#define DEFAULT_AUDIO_OFFSET_MS 40.0f
#else
#define DEFAULT_AUDIO_OFFSET_MS 10.0f
#endif

#define OFFSET_STEP_MS      10.0f   /* one press of [ or ] */
#define OFFSET_LIMIT_MS     300.0f  /* offset is limited to +/- this */

/* ---------- Timing judgement ---------- */
#define PERFECT_WINDOW_MS   60.0f   /* |error| <= this -> PERFECT */
#define GOOD_WINDOW_MS      130.0f  /* |error| <= this -> GOOD, else MISS */
#define COMBO_FOR_X2        8       /* combo needed for a x2 score multiplier */
#define COMBO_FOR_X3        16
#define COMBO_FOR_X4        32

/* ---------- Score and levels ---------- */
#define SCORE_FOOD          100     /* per food, times the combo multiplier */
#define SCORE_PERFECT       20      /* per PERFECT tap, times the multiplier */
#define SCORE_GOOD          10      /* per GOOD tap, times the multiplier */
#define FOOD_PER_LEVEL      3       /* food needed to clear a level */
#define BPM_PER_LEVEL       14.0f   /* each level makes the music this much faster */
#define MAX_BPM             160.0f  /* tempo never goes above this (normal mode only;
                                       the Infinite Version keeps speeding up) */
#define HARDCORE_BPM_PER_LEVEL 35.0f /* Hard Core mode: much faster per level, no cap */
#define HARDCORE_SCORE_MULTIPLIER 1.5f /* Hard Core mode: every point is worth this much */

/* ---------- Win condition ---------- */
/* The player wins after clearing LEVELS_TO_WIN levels (FOOD_PER_LEVEL food
 * each). The snake keeps its length from level to level. On small maps
 * fewer levels are needed, so that the snake never has to fill more than
 * about a quarter of the map: levels = min(LEVELS_TO_WIN, cells / 4 / FOOD_PER_LEVEL).
 * e.g. 5 x 5 -> 2 levels (6 food), 20 x 15 -> 5 levels (15 food). */
#define LEVELS_TO_WIN       5

/* ---------- Food ---------- */
#define BOOSTER_FOOD_CHANCE 30    /* % chance that new food is booster food */

/* ---------- Boosters (see booster.h for how each one works) ---------- */
#define SPEED_BOOST_BEATS        8  /* Speed Booster lasts this many beats (2 steps per beat) */
#define SIZE_REDUCER_AMOUNT      3  /* segments removed by the Size Reducer */
#define SNAKE_MIN_LENGTH         2  /* the Size Reducer never goes below this */
#define MAX_EXTRA_LIVES          3  /* most lives the player can hold */
#define EXTRA_LIFE_FREEZE_BEATS  2  /* beats the snake waits after a life is used */

/* ---------- Menus ---------- */
/* After a round ends, keys are ignored for this long, so W/A/S/D presses
 * made while dying do not move the New Game / Quit selection. */
#define MENU_INPUT_DELAY_S  0.6

/* ---------- Lighting (see lighting.h) ---------- */
#define LIGHT_RADIUS_CELLS   8.0f   /* how far the head's light reaches, in cells */
#define LIGHT_RADIUS_MIN_PX  320.0f /* ...but at least this many pixels (big maps) */
#define LIGHT_AMBIENT        115    /* brightness far from the snake: 0 = black, 255 = no darkening */
#define LIGHT_MAP_DIVIDER    2      /* light map is 1/2 of the screen size (soft shadow edges) */
#define GLOW_MAP_DIVIDER     4      /* glow map is 1/4 of the screen size (cheaper, softer) */

/* ---------- Screen shake strength (pixels) ---------- */
#define SHAKE_EAT       4.0f
#define SHAKE_BOOSTER   8.0f
#define SHAKE_LEVEL_UP  6.0f
#define SHAKE_CRASH     16.0f

/* ---------- Sparkle stars around the head after eating ---------- */
#define SPARKLES_FOOD     4     /* stars after normal food */
#define SPARKLES_BOOSTER  7     /* stars after booster food */

/* ---------- Obstacles ---------- */
#define OBSTACLE_MAX_PERCENT    20  /* never more than this % of the cells are obstacles
                                       (matters in the Infinite Version, where levels go on) */
/* Every level has new obstacles at new random positions, and more of them:
 * level n has OBSTACLE_PERCENT + OBSTACLE_GROWTH_PERCENT * (n - 1) % of the cells. */
#define OBSTACLE_PERCENT        4 /* % of map cells that are obstacles on level 1 (5 x 5 -> 1) */
#define OBSTACLE_GROWTH_PERCENT 2 /* % of map cells added on every new level (at least 1) */
#define OBSTACLE_SAFE_DISTANCE  3 /* no obstacle this close (in cells) to the snake's head */

#endif /* CONFIG_H */
