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

#include <stdlib.h>
#include <time.h>

#define COLOR_BACKGROUND  (Color){ 18, 18, 28, 255 }

Game *GameCreate(void)
{
    Game *game = (Game *)malloc(sizeof(Game));
    if (game == NULL) {
        return NULL;
    }
    srand((unsigned int)time(NULL));    /* different food positions every run */

    game->snake.body = NULL;    /* so the first round frees nothing */
    if (!MapCreate(&game->map, DEFAULT_MAP_WIDTH, DEFAULT_MAP_HEIGHT)) {
        free(game);
        return NULL;
    }
    if (!GameplayStartRound(game)) {
        MapDestroy(&game->map);
        free(game);
        return NULL;
    }
    DrawComputeLayout(game);

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    SetTargetFPS(TARGET_FPS);
    return game;
}

/* Temporary: ENTER restarts. The proper New Game / Quit prompt comes later. */
static void UpdateRoundEnd(Game *game)
{
    if (IsKeyPressed(KEY_ENTER)) {
        GameplayStartRound(game);
    }
}

static void GameUpdate(Game *game)
{
    switch (game->screen) {
        case SCREEN_PLAYING:   GameplayUpdate(game); break;
        case SCREEN_GAME_OVER:
        case SCREEN_WIN:       UpdateRoundEnd(game); break;
    }
}

static void DrawCenteredText(const char *text, int y, int size, Color color)
{
    DrawText(text, (SCREEN_WIDTH - MeasureText(text, size)) / 2, y, size, color);
}

static void DrawRoundEndOverlay(const Game *game)
{
    bool won = (game->screen == SCREEN_WIN);
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.6f));
    DrawCenteredText(won ? "YOU WIN!" : "GAME OVER", SCREEN_HEIGHT / 2 - 50, 60, won ? GOLD : RED);
    DrawCenteredText("Press ENTER to restart", SCREEN_HEIGHT / 2 + 20, 24, RAYWHITE);
}

static void GameDraw(const Game *game)
{
    BeginDrawing();
    ClearBackground(COLOR_BACKGROUND);
    DrawPlayfield(game);
    if (game->screen == SCREEN_GAME_OVER || game->screen == SCREEN_WIN) {
        DrawRoundEndOverlay(game);
    }
    EndDrawing();
}

void GameRunFrame(void *arg)
{
    Game *game = (Game *)arg;
    GameUpdate(game);
    GameDraw(game);
}

bool GameShouldClose(const Game *game)
{
    (void)game;
    return WindowShouldClose();
}

void GameDestroy(Game *game)
{
    if (game == NULL) {
        return;
    }
    SnakeDestroy(&game->snake);
    MapDestroy(&game->map);
    CloseWindow();
    free(game);
}
