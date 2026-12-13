/*
 * gameplay.c - The rules of a round (see gameplay.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling for desktop and web and playing full rounds.
 */
#include "gameplay.h"
#include "config.h"
#include "spawn.h"

/* Food needed to win on the current map (see WIN_* in config.h). */
static int ComputeFoodTarget(const Map *map)
{
    int target = (map->width * map->height) / WIN_CELLS_PER_FOOD;
    if (target < WIN_FOOD_MIN) target = WIN_FOOD_MIN;
    if (target > WIN_FOOD_MAX) target = WIN_FOOD_MAX;
    return target;
}

bool GameplayStartRound(Game *game)
{
    MapClear(&game->map);     /* remove food / obstacles of the last round */

    /* A new snake in the middle of the map, heading right.
     * The previous snake (if any) is freed first. */
    SnakeDestroy(&game->snake);
    GridPos start = { game->map.width / 2, game->map.height / 2 };
    int capacity = game->map.width * game->map.height;
    if (!SnakeCreate(&game->snake, capacity, start, SNAKE_START_LENGTH, DIR_RIGHT)) {
        return false;
    }

    game->foodEaten = 0;
    game->foodTarget = ComputeFoodTarget(&game->map);
    game->stepTimer = 0.0f;

    /* Obstacles first, then food, so food never lands on an obstacle. */
    int cells = game->map.width * game->map.height;
    SpawnObstacles(&game->map, &game->snake, cells * OBSTACLE_PERCENT / 100);
    SpawnFood(&game->map, &game->snake);

    game->menuSelection = 0;    /* end-of-round prompt starts on "New Game" */
    game->screen = SCREEN_PLAYING;
    return true;
}

/* Reads W / A / S / D and queues the new direction for the next step.
 *
 * GetKeyPressed() returns the keys pressed since the last frame, one per
 * call, in order (0 = none left). Unlike IsKeyPressed(), it does not miss
 * a key that was pressed AND released within the same frame, which
 * happens with quick taps or when the browser runs at a low frame rate. */
static void HandleDirectionInput(Game *game)
{
    int key = GetKeyPressed();
    while (key != 0) {
        switch (key) {
            case KEY_W: SnakeSetDirection(&game->snake, DIR_UP);    break;
            case KEY_A: SnakeSetDirection(&game->snake, DIR_LEFT);  break;
            case KEY_S: SnakeSetDirection(&game->snake, DIR_DOWN);  break;
            case KEY_D: SnakeSetDirection(&game->snake, DIR_RIGHT); break;
            default: break;
        }
        key = GetKeyPressed();
    }
}

static bool IsFoodCell(CellType c)
{
    return c == CELL_FOOD || c == CELL_BOOSTER_FOOD;
}

/* True if moving the head to `next` would hit a wall, an obstacle
 * or the snake's own body. */
static bool WillCollide(const Game *game, GridPos next)
{
    if (!MapInBounds(&game->map, next.x, next.y)) {
        return true;                                    /* wall */
    }
    if (MapGet(&game->map, next.x, next.y) == CELL_OBSTACLE) {
        return true;                                    /* obstacle */
    }
    /* On a normal step the tail moves away, so it does not count.
     * When eating, the tail stays, so it DOES count. */
    bool eating = IsFoodCell(MapGet(&game->map, next.x, next.y));
    return SnakeOccupies(&game->snake, next, !eating);  /* itself */
}

/* Called after the head moved onto a food cell. */
static void EatFood(Game *game, GridPos cell)
{
    MapSet(&game->map, cell.x, cell.y, CELL_EMPTY);
    game->foodEaten++;

    if (game->foodEaten >= game->foodTarget) {
        game->screen = SCREEN_WIN;
        return;
    }
    if (!SpawnFood(&game->map, &game->snake)) {
        game->screen = SCREEN_WIN;      /* no room left: the map is full */
    }
}

/* One step of the snake. Called by the step scheduler in GameplayUpdate().
 * Kept separate so the scheduler can later be switched from a fixed
 * timer to the music beat without touching the movement rules. */
static void SnakeStep(Game *game)
{
    GridPos next = SnakeNextHead(&game->snake);
    if (WillCollide(game, next)) {
        game->screen = SCREEN_GAME_OVER;
        return;
    }

    bool eating = IsFoodCell(MapGet(&game->map, next.x, next.y));
    SnakeAdvance(&game->snake, eating);   /* grow by one segment when eating */
    if (eating) {
        EatFood(game, next);
    }
}

void GameplayUpdate(Game *game)
{
    HandleDirectionInput(game);

    /* Step scheduler: fixed time interval for now. */
    game->stepTimer += GetFrameTime();
    /* If the browser tab was hidden, frame time can be huge. Never
     * catch up more than one step, or the snake would teleport. */
    if (game->stepTimer > 2.0f * SNAKE_STEP_SECONDS) {
        game->stepTimer = SNAKE_STEP_SECONDS;
    }
    while (game->stepTimer >= SNAKE_STEP_SECONDS && game->screen == SCREEN_PLAYING) {
        game->stepTimer -= SNAKE_STEP_SECONDS;
        SnakeStep(game);
    }
}
