/*
 * spawn.c - Random placement of food (see spawn.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling with -Wall -Wextra and playing many rounds on
 * small (5 x 5) and large maps; food never appeared on the snake.
 */
#include "spawn.h"
#include "config.h"

#include <stdlib.h>

/* How many random guesses to make before falling back to a scan. */
#define SPAWN_RANDOM_ATTEMPTS 200

static bool IsFree(const Map *map, const Snake *snake, GridPos p)
{
    return MapGet(map, p.x, p.y) == CELL_EMPTY && !SnakeOccupies(snake, p, false);
}

bool SpawnFindFreeCell(const Map *map, const Snake *snake, GridPos *out)
{
    /* 1) Random guesses: x and y are chosen with rand() within the map size. */
    for (int i = 0; i < SPAWN_RANDOM_ATTEMPTS; i++) {
        GridPos p = { rand() % map->width, rand() % map->height };
        if (IsFree(map, snake, p)) {
            *out = p;
            return true;
        }
    }

    /* 2) The map is almost full: count the free cells, then pick the
     *    k-th free cell with rand(), so the choice is still random. */
    int freeCount = 0;
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            if (IsFree(map, snake, (GridPos){ x, y })) freeCount++;
        }
    }
    if (freeCount == 0) {
        return false;
    }

    int target = rand() % freeCount;
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            GridPos p = { x, y };
            if (IsFree(map, snake, p)) {
                if (target == 0) {
                    *out = p;
                    return true;
                }
                target--;
            }
        }
    }
    return false;   /* not reached */
}

bool SpawnFood(Map *map, const Snake *snake)
{
    GridPos p;
    if (!SpawnFindFreeCell(map, snake, &p)) {
        return false;
    }
    /* rand() % 100 is a number 0..99, so this is true BOOSTER_FOOD_CHANCE % of the time. */
    bool isBooster = (rand() % 100) < BOOSTER_FOOD_CHANCE;
    MapSet(map, p.x, p.y, isBooster ? CELL_BOOSTER_FOOD : CELL_FOOD);
    return true;
}

int SpawnObstacleCount(const Map *map, int level)
{
    int cells = map->width * map->height;
    int first = cells * OBSTACLE_PERCENT / 100;
    int extra = cells * OBSTACLE_GROWTH_PERCENT / 100;
    if (extra < 1) {
        extra = 1;                  /* even tiny maps get one more per level */
    }
    int count = first + extra * (level - 1);
    int most = cells * OBSTACLE_MAX_PERCENT / 100;
    return (count < most) ? count : most;   /* endless levels must not fill the map */
}

int SpawnObstacles(Map *map, const Snake *snake, int count)
{
    GridPos head = SnakeSegment(snake, 0);
    int placed = 0;
    int attempts = count * 20;      /* give up eventually on crowded maps */

    while (placed < count && attempts-- > 0) {
        GridPos p;
        if (!SpawnFindFreeCell(map, snake, &p)) {
            break;                  /* no free cell left */
        }

        /* Keep the area around the head clear, so the player always
         * has time to react. abs(dx) + abs(dy) = grid distance. */
        int distance = abs(p.x - head.x) + abs(p.y - head.y);
        if (distance <= OBSTACLE_SAFE_DISTANCE) {
            continue;
        }
        /* Also keep the head's line of movement free (its row when moving
         * left / right, its column when moving up / down), so a new
         * obstacle never appears straight in front of the snake. */
        bool horizontal = (snake->dir == DIR_LEFT || snake->dir == DIR_RIGHT);
        if (horizontal ? (p.y == head.y) : (p.x == head.x)) {
            continue;
        }

        /* Try it; undo if it cuts the map into pieces. */
        MapSet(map, p.x, p.y, CELL_OBSTACLE);
        if (MapIsConnected(map)) {
            placed++;
        } else {
            MapSet(map, p.x, p.y, CELL_EMPTY);
        }
    }
    return placed;
}
