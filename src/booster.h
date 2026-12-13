/*
 * booster.h - The three boosters and their effects.
 *
 * Eating booster food (the yellow diamond) gives ONE booster whose type
 * is chosen with rand() % BOOSTER_TYPE_COUNT:
 *
 *   SPEED       For SPEED_BOOST_BEATS beats the snake takes TWO steps per
 *               beat: one on the beat and one exactly halfway between
 *               beats (the half beat). The music does not change, so the
 *               snake simply moves on 8th notes instead of quarter notes.
 *   SIZE        The snake loses SIZE_REDUCER_AMOUNT segments from its tail
 *               (but never becomes shorter than SNAKE_MIN_LENGTH).
 *   EXTRA LIFE  +1 life (up to MAX_EXTRA_LIVES). When the snake would hit
 *               a wall, an obstacle or itself, one life is used instead of
 *               ending the game: the step is cancelled and the snake waits
 *               EXTRA_LIFE_FREEZE_BEATS beats so the player can turn away.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: unit tests in tests/test_logic.c and by playing with
 * BOOSTER_FOOD_CHANCE temporarily set to 100.
 */
#ifndef BOOSTER_H
#define BOOSTER_H

#include <stdbool.h>
#include "snake.h"

typedef enum {
    BOOSTER_SPEED = 0,
    BOOSTER_SIZE_REDUCER,
    BOOSTER_EXTRA_LIFE,
    BOOSTER_TYPE_COUNT      /* number of booster types (keep last) */
} BoosterType;

typedef struct {
    int extraLives;             /* lives that can absorb one collision each */
    double speedUntilBeat;      /* speed boost is active while beat < this */
    long freezeUntilHalfBeat;   /* after losing a life the snake waits until here */

    /* For the on-screen "you got ..." banner */
    bool hasLastPickup;
    BoosterType lastType;
    double lastPickupBeat;
} Boosters;

/* Clears all boosters for a new round. */
void BoostersReset(Boosters *b);

/* Chooses a random booster type with rand(). */
BoosterType BoosterRandomType(void);

/* Applies the effect of booster `type`, picked up at music position `beat`. */
void BoosterApply(Boosters *b, Snake *snake, BoosterType type, double beat);

/* True while the Speed Booster is active at music position `beat`. */
bool BoosterSpeedActive(const Boosters *b, double beat);

/* Name shown on screen, e.g. "SPEED x2". */
const char *BoosterName(BoosterType type);

#endif /* BOOSTER_H */
