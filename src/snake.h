/*
 * snake.h - The snake: its body, direction and movement.
 *
 * The body is a RING BUFFER allocated with malloc():
 *   - capacity = number of map cells (the snake can never be longer)
 *   - body[head] is the head segment
 *   - segment i (0 = head) is at body[(head - i + capacity) % capacity]
 * Moving one step only writes the new head and advances `head`;
 * the old tail is "dropped" simply by not counting it in `length`.
 * So a step costs O(1) no matter how long the snake is.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling with -Wall -Wextra, playing in desktop and web
 * builds (turning, 180-degree reversal blocked, wall and self collision).
 */
#ifndef SNAKE_H
#define SNAKE_H

#include <stdbool.h>

#define SNAKE_TURN_QUEUE 2  /* turns that can be pressed ahead of the steps */

/* A cell coordinate on the grid (not pixels). */
typedef struct {
    int x;
    int y;
} GridPos;

typedef enum {
    DIR_UP = 0,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

typedef struct {
    GridPos *body;       /* ring buffer, `capacity` entries, malloc'd */
    int capacity;        /* max length = map width * height */
    int head;            /* index of the head inside `body` */
    int length;          /* number of segments currently in use */
    Direction dir;       /* direction of the last step taken */
    Direction nextDir;   /* direction of the next step (= turnQueue[0], or dir) */
    /* Turns pressed but not yet taken, oldest first. Two quick presses
     * (e.g. W then A for a U-turn) are both kept and used on the next
     * two steps, instead of the second press overwriting the first. */
    Direction turnQueue[SNAKE_TURN_QUEUE];
    int queuedTurns;
} Snake;

/* Allocates the body and places a straight snake whose head is at `start`,
 * with the rest of the body trailing behind it (opposite to `dir`).
 * Returns false if malloc fails. Call SnakeDestroy() when done. */
bool SnakeCreate(Snake *snake, int capacity, GridPos start, int length, Direction dir);

/* Frees the body and resets the struct. */
void SnakeDestroy(Snake *snake);

/* Segment i of the body, 0 = head, length-1 = tail. */
GridPos SnakeSegment(const Snake *snake, int i);

/* Requests a new direction (added to the turn queue). A 180-degree turn
 * (e.g. LEFT while moving RIGHT) is ignored, because it would make the
 * head hit the neck. Pressing the opposite of a queued turn replaces it
 * (the player changed their mind before the step happened). */
void SnakeSetDirection(Snake *snake, Direction dir);

/* Where the head will be after the next step (uses nextDir). */
GridPos SnakeNextHead(const Snake *snake);

/* Moves one cell in nextDir. If `grow` is true the tail stays,
 * so the snake becomes one segment longer. */
void SnakeAdvance(Snake *snake, bool grow);

/* Removes `amount` segments from the tail, keeping at least `minLength`. */
void SnakeShrink(Snake *snake, int amount, int minLength);

/* True if any segment is at `pos`. With ignoreTail = true the tail is
 * skipped: on a normal step the tail moves away, so the head may
 * legally move into the cell the tail is leaving. */
bool SnakeOccupies(const Snake *snake, GridPos pos, bool ignoreTail);

#endif /* SNAKE_H */
