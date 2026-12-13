/*
 * map.c - Allocation and access functions for the grid (see map.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling with -Wall -Wextra and drawing the grid on screen.
 */
#include "map.h"

#include <stdlib.h>

bool MapCreate(Map *map, int width, int height)
{
    /* One contiguous block: width * height cells. */
    map->cells = (CellType *)malloc((size_t)width * (size_t)height * sizeof(CellType));
    if (map->cells == NULL) {
        map->width = 0;
        map->height = 0;
        return false;
    }

    map->width = width;
    map->height = height;

    for (int i = 0; i < width * height; i++) {
        map->cells[i] = CELL_EMPTY;
    }
    return true;
}

void MapDestroy(Map *map)
{
    free(map->cells);       /* free(NULL) is allowed, so this is always safe */
    map->cells = NULL;      /* avoid a dangling pointer */
    map->width = 0;
    map->height = 0;
}

bool MapInBounds(const Map *map, int x, int y)
{
    return x >= 0 && x < map->width && y >= 0 && y < map->height;
}

CellType MapGet(const Map *map, int x, int y)
{
    return map->cells[y * map->width + x];
}

void MapSet(Map *map, int x, int y, CellType type)
{
    map->cells[y * map->width + x] = type;
}
