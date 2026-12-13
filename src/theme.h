/*
 * theme.h - The look of each level: board colors and obstacle type.
 *
 * Level 1 Stone Garden  - blue-grey board, stone blocks
 * Level 2 Canyon        - brown board, round boulders
 * Level 3 Frozen Lake   - icy blue board, ice crystals
 * Level 4 Autumn Forest - dark teal board, autumn trees
 * Level 5 Volcano       - dark red board, glowing lava rocks
 * (after level 5 the themes repeat)
 *
 * The themes are returned by a function with a switch instead of being
 * stored in a global table, because the project uses no global variables.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: playing through all levels in the desktop and web builds.
 */
#ifndef THEME_H
#define THEME_H

#include "raylib.h"

typedef enum {
    OBSTACLE_STONE = 0,
    OBSTACLE_BOULDER,
    OBSTACLE_ICE,
    OBSTACLE_TREE,
    OBSTACLE_LAVA,
    OBSTACLE_KIND_COUNT
} ObstacleKind;

typedef struct {
    const char *name;       /* shown in the level-up banner */
    Color tileLight;        /* checkerboard colors */
    Color tileDark;
    Color panel;            /* frame around the board */
    ObstacleKind obstacle;  /* what the obstacles look like */
} LevelTheme;

/* The theme of level `level` (1, 2, ...). */
LevelTheme ThemeForLevel(int level);

#endif /* THEME_H */
