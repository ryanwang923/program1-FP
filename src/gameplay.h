/*
 * gameplay.h - The rules of a round: starting it, moving the snake,
 * collisions, eating food, winning and losing.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling for desktop and web and playing full rounds.
 */
#ifndef GAMEPLAY_H
#define GAMEPLAY_H

#include <stdbool.h>
#include "game.h"

/* Resets the map contents and the snake and spawns the first food.
 * Can be called again for every new round without leaking memory.
 * Returns false if an allocation fails. */
bool GameplayStartRound(Game *game);

/* Per-frame update while the screen is SCREEN_PLAYING. */
void GameplayUpdate(Game *game);

/* Pauses / resumes the round (music included). */
void GameplaySetPaused(Game *game, bool paused);

/* Leaves the current round without a result (from the pause menu). */
void GameplayQuitRound(Game *game);

#endif /* GAMEPLAY_H */
