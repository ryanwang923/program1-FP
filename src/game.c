/*
 * game.c - Game lifecycle, per-frame update and drawing.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling for desktop and web and running both builds.
 */
#include "game.h"
#include "config.h"

#include <stdlib.h>

/* ---------- Colors (local constants, not global variables) ---------- */
#define COLOR_BACKGROUND  (Color){ 18, 18, 28, 255 }
#define COLOR_GRID_LIGHT  (Color){ 34, 40, 58, 255 }
#define COLOR_GRID_DARK   (Color){ 28, 33, 48, 255 }

/* Chooses a cell size so the whole map fits inside the window,
 * then centers the board horizontally and vertically. */
static void ComputeBoardLayout(Game *game)
{
    int availableW = SCREEN_WIDTH - 2 * BOARD_MARGIN;
    int availableH = SCREEN_HEIGHT - HUD_HEIGHT - 2 * BOARD_MARGIN;

    int sizeByWidth = availableW / game->map.width;
    int sizeByHeight = availableH / game->map.height;
    game->cellSize = (sizeByWidth < sizeByHeight) ? sizeByWidth : sizeByHeight;

    int boardW = game->cellSize * game->map.width;
    int boardH = game->cellSize * game->map.height;
    game->boardOrigin.x = (float)((SCREEN_WIDTH - boardW) / 2);
    game->boardOrigin.y = (float)(HUD_HEIGHT + (SCREEN_HEIGHT - HUD_HEIGHT - boardH) / 2);
}

Game *GameCreate(void)
{
    Game *game = (Game *)malloc(sizeof(Game));
    if (game == NULL) {
        return NULL;
    }

    if (!MapCreate(&game->map, DEFAULT_MAP_WIDTH, DEFAULT_MAP_HEIGHT)) {
        free(game);
        return NULL;
    }

    game->screen = SCREEN_PLAYING;
    ComputeBoardLayout(game);

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    SetTargetFPS(TARGET_FPS);
    return game;
}

/* Game logic for one frame. Empty for now: movement comes next. */
static void GameUpdate(Game *game)
{
    (void)game;
}

/* Draws the grid as a checkerboard so individual cells are visible. */
static void DrawBoard(const Game *game)
{
    for (int y = 0; y < game->map.height; y++) {
        for (int x = 0; x < game->map.width; x++) {
            Color c = ((x + y) % 2 == 0) ? COLOR_GRID_LIGHT : COLOR_GRID_DARK;
            DrawRectangle((int)game->boardOrigin.x + x * game->cellSize,
                          (int)game->boardOrigin.y + y * game->cellSize,
                          game->cellSize, game->cellSize, c);
        }
    }
}

static void GameDraw(const Game *game)
{
    BeginDrawing();
    ClearBackground(COLOR_BACKGROUND);
    DrawText(TextFormat("Map: %d x %d", game->map.width, game->map.height),
             BOARD_MARGIN, 20, 24, RAYWHITE);
    DrawBoard(game);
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
    MapDestroy(&game->map);
    CloseWindow();
    free(game);
}
