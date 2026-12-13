/*
 * theme.c - The look of each level (see theme.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: playing through all levels in the desktop and web builds.
 */
#include "theme.h"

LevelTheme ThemeForLevel(int level)
{
    LevelTheme t;
    /* (level - 1) % OBSTACLE_KIND_COUNT: 0..4, so the themes repeat after 5. */
    int index = (level < 1) ? 0 : (level - 1) % OBSTACLE_KIND_COUNT;
    switch (index) {
        case 1:
            t.name = "CANYON";
            t.tileLight = (Color){ 58, 44, 38, 255 };
            t.tileDark  = (Color){ 51, 39, 33, 255 };
            t.panel     = (Color){ 76, 58, 48, 255 };
            t.obstacle  = OBSTACLE_BOULDER;
            break;
        case 2:
            t.name = "FROZEN LAKE";
            t.tileLight = (Color){ 32, 50, 72, 255 };
            t.tileDark  = (Color){ 27, 43, 63, 255 };
            t.panel     = (Color){ 48, 72, 98, 255 };
            t.obstacle  = OBSTACLE_ICE;
            break;
        case 3:
            t.name = "AUTUMN FOREST";
            t.tileLight = (Color){ 25, 46, 43, 255 };
            t.tileDark  = (Color){ 21, 39, 37, 255 };
            t.panel     = (Color){ 36, 64, 58, 255 };
            t.obstacle  = OBSTACLE_TREE;
            break;
        case 4:
            t.name = "VOLCANO";
            t.tileLight = (Color){ 52, 27, 30, 255 };
            t.tileDark  = (Color){ 44, 22, 25, 255 };
            t.panel     = (Color){ 74, 36, 38, 255 };
            t.obstacle  = OBSTACLE_LAVA;
            break;
        default:
            t.name = "STONE GARDEN";
            t.tileLight = (Color){ 33, 39, 56, 255 };
            t.tileDark  = (Color){ 29, 34, 50, 255 };
            t.panel     = (Color){ 40, 46, 66, 255 };
            t.obstacle  = OBSTACLE_STONE;
            break;
    }
    return t;
}
