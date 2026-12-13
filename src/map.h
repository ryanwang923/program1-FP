/*
 * map.h - The 2D grid the snake moves on.
 *
 * The grid is stored as ONE block of memory allocated with malloc():
 * cell (x, y) lives at index  y * width + x.
 * A single block means a single free(), and it is easy to reallocate
 * when the player starts a new game with a different map size.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling with -Wall -Wextra and drawing the grid on screen.
 */
#ifndef MAP_H
#define MAP_H

#include <stdbool.h>

/* What occupies a single grid cell. The snake body is stored separately
 * (in the snake struct), so the map only holds static things. */
typedef enum {
    CELL_EMPTY = 0,
    CELL_OBSTACLE,
    CELL_FOOD,
    CELL_BOOSTER_FOOD
} CellType;

typedef struct {
    int width;          /* number of columns (x direction) */
    int height;         /* number of rows    (y direction) */
    CellType *cells;    /* width * height cells, allocated with malloc */
} Map;

/* Allocates the cell array and fills it with CELL_EMPTY.
 * Returns false if malloc fails. Call MapDestroy() when done. */
bool MapCreate(Map *map, int width, int height);

/* Frees the cell array and resets the struct so it is safe to reuse. */
void MapDestroy(Map *map);

/* True if (x, y) is inside the map. Used for wall collision later. */
bool MapInBounds(const Map *map, int x, int y);

/* Read / write one cell. (x, y) must be inside the map. */
CellType MapGet(const Map *map, int x, int y);
void MapSet(Map *map, int x, int y, CellType type);

/* Sets every cell back to CELL_EMPTY. */
void MapClear(Map *map);

/* Removes every obstacle (food stays). Used when a new level starts. */
void MapClearObstacles(Map *map);

/* True if every non-obstacle cell can be reached from every other one
 * (moving up / down / left / right). Used to make sure obstacles never
 * cut the map into separate areas, which could trap food out of reach.
 * Uses a breadth-first search with a temporary malloc'd queue. */
bool MapIsConnected(const Map *map);

#endif /* MAP_H */
