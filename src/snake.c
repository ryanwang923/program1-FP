/*
 * snake.c - Snake body (ring buffer) and movement (see snake.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling with -Wall -Wextra, playing in desktop and web
 * builds (turning, 180-degree reversal blocked, wall and self collision).
 */
#include "snake.h"

#include <stdlib.h>

/* One cell offset per direction: UP, DOWN, LEFT, RIGHT.
 * y grows downward on screen, so UP is y - 1. */
static GridPos DirectionOffset(Direction dir)
{
    switch (dir) {
        case DIR_UP:    return (GridPos){  0, -1 };
        case DIR_DOWN:  return (GridPos){  0,  1 };
        case DIR_LEFT:  return (GridPos){ -1,  0 };
        case DIR_RIGHT: return (GridPos){  1,  0 };
    }
    return (GridPos){ 0, 0 };
}

static bool IsOpposite(Direction a, Direction b)
{
    return (a == DIR_UP && b == DIR_DOWN) || (a == DIR_DOWN && b == DIR_UP) ||
           (a == DIR_LEFT && b == DIR_RIGHT) || (a == DIR_RIGHT && b == DIR_LEFT);
}

bool SnakeCreate(Snake *snake, int capacity, GridPos start, int length, Direction dir)
{
    snake->body = (GridPos *)malloc((size_t)capacity * sizeof(GridPos));
    if (snake->body == NULL) {
        snake->capacity = 0;
        snake->length = 0;
        return false;
    }

    snake->capacity = capacity;
    snake->length = length;
    snake->dir = dir;
    snake->nextDir = dir;

    /* Fill the buffer from tail (index 0) to head (index length-1),
     * each segment one cell further in `dir`. */
    GridPos step = DirectionOffset(dir);
    for (int i = 0; i < length; i++) {
        int behind = length - 1 - i;    /* how many cells behind the head */
        snake->body[i].x = start.x - step.x * behind;
        snake->body[i].y = start.y - step.y * behind;
    }
    /* The unused part of the buffer would contain random memory. Fill it
     * with the tail position, so reading "the cell behind the tail"
     * (used by the smooth-movement animation) is always a sane value. */
    for (int i = length; i < capacity; i++) {
        snake->body[i] = snake->body[0];
    }
    snake->head = length - 1;
    return true;
}

void SnakeDestroy(Snake *snake)
{
    free(snake->body);
    snake->body = NULL;
    snake->capacity = 0;
    snake->length = 0;
}

GridPos SnakeSegment(const Snake *snake, int i)
{
    /* Adding capacity before % keeps the index non-negative. */
    return snake->body[(snake->head - i + snake->capacity) % snake->capacity];
}

void SnakeSetDirection(Snake *snake, Direction dir)
{
    /* Compare with the direction of the LAST STEP, not nextDir:
     * otherwise pressing UP then LEFT quickly while moving RIGHT
     * could sneak in a reversal before the snake has moved. */
    if (!IsOpposite(snake->dir, dir)) {
        snake->nextDir = dir;
    }
}

GridPos SnakeNextHead(const Snake *snake)
{
    GridPos head = SnakeSegment(snake, 0);
    GridPos step = DirectionOffset(snake->nextDir);
    return (GridPos){ head.x + step.x, head.y + step.y };
}

void SnakeAdvance(Snake *snake, bool grow)
{
    GridPos newHead = SnakeNextHead(snake);

    snake->head = (snake->head + 1) % snake->capacity;
    snake->body[snake->head] = newHead;
    snake->dir = snake->nextDir;

    if (grow && snake->length < snake->capacity) {
        snake->length++;
    }
    /* Not growing: length stays the same, so the oldest segment
     * (the previous tail) is no longer counted. */
}

void SnakeShrink(Snake *snake, int amount, int minLength)
{
    /* In the ring buffer the tail is simply the oldest counted entry,
     * so shrinking only means counting fewer segments. */
    snake->length -= amount;
    if (snake->length < minLength) {
        snake->length = minLength;
    }
}

bool SnakeOccupies(const Snake *snake, GridPos pos, bool ignoreTail)
{
    int count = ignoreTail ? snake->length - 1 : snake->length;
    for (int i = 0; i < count; i++) {
        GridPos s = SnakeSegment(snake, i);
        if (s.x == pos.x && s.y == pos.y) {
            return true;
        }
    }
    return false;
}
