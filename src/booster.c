/*
 * booster.c - Booster effects (see booster.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: unit tests in tests/test_logic.c and by playing with
 * BOOSTER_FOOD_CHANCE temporarily set to 100.
 */
#include "booster.h"
#include "config.h"

#include <stdlib.h>

void BoostersReset(Boosters *b)
{
    b->extraLives = 0;
    b->speedUntilBeat = -1.0;
    b->freezeUntilHalfBeat = -1;
    b->hasLastPickup = false;
}

BoosterType BoosterRandomType(void)
{
    return (BoosterType)(rand() % BOOSTER_TYPE_COUNT);
}

void BoosterApply(Boosters *b, Snake *snake, BoosterType type, double beat)
{
    switch (type) {
        case BOOSTER_SPEED:
            /* Picking up another one while active restarts the duration. */
            b->speedUntilBeat = beat + SPEED_BOOST_BEATS;
            break;
        case BOOSTER_SIZE_REDUCER:
            SnakeShrink(snake, SIZE_REDUCER_AMOUNT, SNAKE_MIN_LENGTH);
            break;
        case BOOSTER_EXTRA_LIFE:
            if (b->extraLives < MAX_EXTRA_LIVES) {
                b->extraLives++;
            }
            break;
        default:
            break;
    }
    b->hasLastPickup = true;
    b->lastType = type;
    b->lastPickupBeat = beat;
}

bool BoosterSpeedActive(const Boosters *b, double beat)
{
    return beat < b->speedUntilBeat;
}

const char *BoosterName(BoosterType type)
{
    switch (type) {
        case BOOSTER_SPEED:        return "SPEED x2";
        case BOOSTER_SIZE_REDUCER: return "SIZE REDUCER";
        case BOOSTER_EXTRA_LIFE:   return "EXTRA LIFE";
        default:                   return "?";
    }
}
