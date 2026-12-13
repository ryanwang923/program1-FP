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

void MapClear(Map *map)
{
    for (int i = 0; i < map->width * map->height; i++) {
        map->cells[i] = CELL_EMPTY;
    }
}

void MapClearObstacles(Map *map)
{
    for (int i = 0; i < map->width * map->height; i++) {
        if (map->cells[i] == CELL_OBSTACLE) {
            map->cells[i] = CELL_EMPTY;
        }
    }
}

bool MapIsConnected(const Map *map)
{
    int total = map->width * map->height;

    /* Temporary arrays for the search: which cells were already found,
     * and a queue of cell indices still to visit. Freed before returning. */
    bool *visited = (bool *)calloc((size_t)total, sizeof(bool));
    int *queue = (int *)malloc((size_t)total * sizeof(int));
    if (visited == NULL || queue == NULL) {
        free(visited);
        free(queue);
        return false;
    }

    /* Count open cells and remember one of them as the starting point. */
    int openCells = 0;
    int start = -1;
    for (int i = 0; i < total; i++) {
        if (map->cells[i] != CELL_OBSTACLE) {
            openCells++;
            if (start < 0) start = i;
        }
    }
    if (openCells == 0) {
        free(visited);
        free(queue);
        return true;
    }

    /* Breadth-first search from `start`. */
    int head = 0, tail = 0, reached = 0;
    queue[tail++] = start;
    visited[start] = true;
    while (head < tail) {
        int index = queue[head++];
        reached++;
        int x = index % map->width;
        int y = index / map->width;

        const int dx[4] = { 0, 0, -1, 1 };
        const int dy[4] = { -1, 1, 0, 0 };
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d];
            int ny = y + dy[d];
            if (!MapInBounds(map, nx, ny)) continue;
            int n = ny * map->width + nx;
            if (!visited[n] && map->cells[n] != CELL_OBSTACLE) {
                visited[n] = true;
                queue[tail++] = n;
            }
        }
    }

    free(visited);
    free(queue);
    return reached == openCells;   /* every open cell was reached */
}
