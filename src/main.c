/*
 * main.c - Entry point of Rhythm Snake.
 *
 * main() only creates the game, runs the main loop and cleans up.
 * All logic lives in game.c and the other modules.
 *
 * Desktop vs. web: a browser cannot run an endless while-loop, so the
 * web build hands GameRunFrame() to emscripten_set_main_loop_arg(),
 * which calls it once per browser frame with the Game pointer as argument.
 * This is why no global variable is needed to reach the game state.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling for desktop and web and running both builds.
 */
#include <stddef.h>   /* NULL */
#include "game.h"

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

int main(void)
{
    Game *game = GameCreate();
    if (game == NULL) {
        return 1;
    }

#if defined(PLATFORM_WEB)
    emscripten_set_main_loop_arg(GameRunFrame, game, 0, 1);
#else
    while (!GameShouldClose(game)) {
        GameRunFrame(game);
    }
#endif

    GameDestroy(game);
    return 0;
}
