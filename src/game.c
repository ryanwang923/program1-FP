/*
 * game.c - Game lifecycle and per-frame screen dispatch.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling for desktop and web and running both builds.
 */
#include "game.h"
#include "config.h"
#include "draw.h"
#include "gameplay.h"
#include "screens.h"
#include "storage.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

#define COLOR_BACKGROUND  (Color){ 18, 18, 28, 255 }

Game *GameCreate(void)
{
    Game *game = (Game *)malloc(sizeof(Game));
    if (game == NULL) {
        return NULL;
    }
    /* Start from all-zero: pointers NULL, counters 0, strings empty.
     * The map and snake are allocated later, when the player has
     * entered the map size. */
    memset(game, 0, sizeof(Game));
    srand((unsigned int)time(NULL));    /* different random positions every run */

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    SetTargetFPS(TARGET_FPS);
    SetExitKey(KEY_NULL);   /* ESC must not close the window; use the Quit option */
    UiTextLoad(&game->text);    /* fonts need the window (OpenGL) to exist */
    LightingInit(&game->light); /* off-screen textures, also need OpenGL */

    AudioInit(&game->audio);    /* after InitWindow; the game also runs without sound */
    game->rhythm.offsetMs = DEFAULT_AUDIO_OFFSET_MS;
    game->highScore = StorageLoadHighScore();

    ScreensOpenMapInput(game);
    return game;
}

static void GameUpdate(Game *game)
{
    if (IsKeyPressed(KEY_F3)) {
        game->showDebug = !game->showDebug;
    }
    switch (game->screen) {
        case SCREEN_MAP_INPUT: ScreensUpdateMapInput(game); break;
        case SCREEN_PLAYING:   GameplayUpdate(game);        break;
        case SCREEN_PAUSED:    ScreensUpdatePaused(game);   break;
        case SCREEN_GAME_OVER:
        case SCREEN_WIN:       ScreensUpdateRoundEnd(game); break;
        case SCREEN_GOODBYE:   ScreensUpdateGoodbye(game);  break;
    }
}

static void GameDraw(const Game *game)
{
    BeginDrawing();
    ClearBackground(COLOR_BACKGROUND);
    switch (game->screen) {
        case SCREEN_MAP_INPUT:
            ScreensDrawMapInput(game);
            break;
        case SCREEN_PLAYING:
            DrawPlayfield(game);
            break;
        case SCREEN_PAUSED:
            DrawPlayfield(game);
            ScreensDrawPaused(game);
            break;
        case SCREEN_GAME_OVER:
        case SCREEN_WIN:
            DrawPlayfield(game);        /* the final board stays visible behind the prompt */
            ScreensDrawRoundEnd(game);
            break;
        case SCREEN_GOODBYE:
            ScreensDrawGoodbye(game);
            break;
    }
    if (game->showDebug) {
        UiDrawText(&game->text, TextFormat("FPS %d  beat %.2f  music %.2f  clockOk %d  offset %.0f ms",
                   GetFPS(), game->rhythm.beat, AudioMusicBeat(&game->audio),
                   AudioMusicClockOk(&game->audio), game->rhythm.offsetMs),
                   10, SCREEN_HEIGHT - 24, 16, YELLOW);
    }
    EndDrawing();
}

void GameRunFrame(void *arg)
{
    Game *game = (Game *)arg;
    AudioUpdate(&game->audio);  /* keep the music buffers filled */
    GameUpdate(game);
    EffectsUpdate(&game->fx, GetFrameTime());
    GameDraw(game);
}

bool GameShouldClose(const Game *game)
{
    return game->quitRequested || WindowShouldClose();
}

void GameDestroy(Game *game)
{
    if (game == NULL) {
        return;
    }
    SnakeDestroy(&game->snake);
    MapDestroy(&game->map);
    AudioClose(&game->audio);
    UiTextUnload(&game->text);
    LightingUnload(&game->light);
    CloseWindow();
    free(game);
}
