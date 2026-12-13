/*
 * draw.h - Drawing of the board, snake, food and HUD.
 * Drawing functions only READ the game state (const Game *).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: visual inspection in desktop and web builds.
 */
#ifndef DRAW_H
#define DRAW_H

#include "game.h"

/* Chooses a cell size so the whole map fits inside the window and
 * centers the board. Call whenever the map size changes. */
void DrawComputeLayout(Game *game);

/* Draws the board with everything on it plus the HUD. */
void DrawPlayfield(const Game *game);

#endif /* DRAW_H */
