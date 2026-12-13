/*
 * screens.h - Menu screens: map size input and the end-of-round prompt
 * (New Game / Quit).
 *
 * The map size is entered INSIDE the game window, because the web build
 * has no console for scanf().
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling for desktop and web; typing valid and invalid
 * sizes (4, 41, empty, 5 x 40) and using both menu options.
 */
#ifndef SCREENS_H
#define SCREENS_H

#include "game.h"

/* Switches to the map size input screen (keeps the last typed values). */
void ScreensOpenMapInput(Game *game);

void ScreensUpdateMapInput(Game *game);
void ScreensDrawMapInput(const Game *game);

/* Pause menu: resume, quit to the map screen, or adjust the audio offset. */
void ScreensUpdatePaused(Game *game);
void ScreensDrawPaused(const Game *game);

/* End of round: "New Game" goes back to the map input screen,
 * "Quit" closes the program (desktop) or shows a goodbye screen (web). */
void ScreensUpdateRoundEnd(Game *game);
void ScreensDrawRoundEnd(const Game *game);

/* Web only: shown after choosing Quit, since a page cannot close itself. */
void ScreensUpdateGoodbye(Game *game);
void ScreensDrawGoodbye(const Game *game);

#endif /* SCREENS_H */
