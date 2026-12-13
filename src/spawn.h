/*
 * spawn.h - Random placement of food on the map using rand().
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling with -Wall -Wextra and playing many rounds on
 * small (5 x 5) and large maps; food never appeared on the snake.
 */
#ifndef SPAWN_H
#define SPAWN_H

#include <stdbool.h>
#include "map.h"
#include "snake.h"

/* Picks a random EMPTY cell that the snake does not occupy.
 * First tries rand() % width / rand() % height a number of times;
 * if the map is very full it falls back to scanning for a free cell.
 * Returns false if there is no free cell at all. */
bool SpawnFindFreeCell(const Map *map, const Snake *snake, GridPos *out);

/* Places one piece of food at a random free cell.
 * With probability BOOSTER_FOOD_CHANCE % (decided with rand()) it is
 * booster food instead of normal food. Returns false if the map is full. */
bool SpawnFood(Map *map, const Snake *snake);

/* How many obstacles level `level` (1, 2, ...) has on this map:
 * OBSTACLE_PERCENT % of the cells on level 1, and OBSTACLE_GROWTH_PERCENT %
 * (at least 1) more on every following level.
 * e.g. 20 x 15: 12, 18, 24, 30, 36.   5 x 5: 1, 2, 3. */
int SpawnObstacleCount(const Map *map, int level);

/* Places up to `count` obstacles at random free cells (rand()).
 * An obstacle is never placed:
 *   - within OBSTACLE_SAFE_DISTANCE cells of the snake's head,
 *   - in the head's row / column of movement (the path ahead stays open), and
 *   - where it would split the map into separate areas.
 * Returns how many obstacles were actually placed. */
int SpawnObstacles(Map *map, const Snake *snake, int count);

#endif /* SPAWN_H */
