/*
 * game.c - Game lifecycle, per-frame update and drawing.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling for desktop and web and running both builds.
 */
#include "game.h"
#include "config.h"

#include <stdlib.h>

/* ---------- Colors (macros, not global variables) ---------- */
#define COLOR_BACKGROUND  (Color){ 18, 18, 28, 255 }
#define COLOR_GRID_LIGHT  (Color){ 34, 40, 58, 255 }
#define COLOR_GRID_DARK   (Color){ 28, 33, 48, 255 }
#define COLOR_SNAKE_HEAD  (Color){ 140, 255, 120, 255 }
#define COLOR_SNAKE_BODY  (Color){ 70, 200, 90, 255 }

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

/* Starts a fresh round on the current map: a new snake in the middle
 * of the map, heading right. Frees the previous snake first, so this
 * can be called again for every restart without leaking memory. */
static bool StartRound(Game *game)
{
    SnakeDestroy(&game->snake);

    GridPos start = { game->map.width / 2, game->map.height / 2 };
    int capacity = game->map.width * game->map.height;
    if (!SnakeCreate(&game->snake, capacity, start, SNAKE_START_LENGTH, DIR_RIGHT)) {
        return false;
    }

    game->stepTimer = 0.0f;
    game->screen = SCREEN_PLAYING;
    return true;
}

Game *GameCreate(void)
{
    Game *game = (Game *)malloc(sizeof(Game));
    if (game == NULL) {
        return NULL;
    }
    game->snake.body = NULL;    /* so the first StartRound() frees nothing */

    if (!MapCreate(&game->map, DEFAULT_MAP_WIDTH, DEFAULT_MAP_HEIGHT)) {
        free(game);
        return NULL;
    }
    if (!StartRound(game)) {
        MapDestroy(&game->map);
        free(game);
        return NULL;
    }
    ComputeBoardLayout(game);

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    SetTargetFPS(TARGET_FPS);
    return game;
}

/* Reads W / A / S / D and queues the new direction for the next step.
 *
 * GetKeyPressed() returns the keys pressed since the last frame, one per
 * call, in order (0 = none left). Unlike IsKeyPressed(), it does not miss
 * a key that was pressed AND released within the same frame, which
 * happens with quick taps or when the browser runs at a low frame rate. */
static void HandleDirectionInput(Game *game)
{
    int key = GetKeyPressed();
    while (key != 0) {
        switch (key) {
            case KEY_W: SnakeSetDirection(&game->snake, DIR_UP);    break;
            case KEY_A: SnakeSetDirection(&game->snake, DIR_LEFT);  break;
            case KEY_S: SnakeSetDirection(&game->snake, DIR_DOWN);  break;
            case KEY_D: SnakeSetDirection(&game->snake, DIR_RIGHT); break;
            default: break;
        }
        key = GetKeyPressed();
    }
}

/* True if moving the head to `next` would hit a wall or the body. */
static bool WillCollide(const Game *game, GridPos next)
{
    if (!MapInBounds(&game->map, next.x, next.y)) {
        return true;                                    /* wall */
    }
    /* The tail moves away during this step, so it does not count. */
    return SnakeOccupies(&game->snake, next, true);     /* itself */
}

/* One step of the snake. Called by the step scheduler in UpdatePlaying().
 * Kept separate so the scheduler can later be switched from a fixed
 * timer to the music beat without touching the movement rules. */
static void SnakeStep(Game *game)
{
    GridPos next = SnakeNextHead(&game->snake);
    if (WillCollide(game, next)) {
        game->screen = SCREEN_GAME_OVER;
        return;
    }
    SnakeAdvance(&game->snake, false);
}

static void UpdatePlaying(Game *game)
{
    HandleDirectionInput(game);

    /* Step scheduler: fixed time interval for now. */
    game->stepTimer += GetFrameTime();
    /* If the browser tab was hidden, frame time can be huge. Never
     * catch up more than one step, or the snake would teleport. */
    if (game->stepTimer > 2.0f * SNAKE_STEP_SECONDS) {
        game->stepTimer = SNAKE_STEP_SECONDS;
    }
    while (game->stepTimer >= SNAKE_STEP_SECONDS && game->screen == SCREEN_PLAYING) {
        game->stepTimer -= SNAKE_STEP_SECONDS;
        SnakeStep(game);
    }
}

/* Temporary: ENTER restarts. The proper New Game / Quit prompt comes later. */
static void UpdateGameOver(Game *game)
{
    if (IsKeyPressed(KEY_ENTER)) {
        StartRound(game);
    }
}

static void GameUpdate(Game *game)
{
    switch (game->screen) {
        case SCREEN_PLAYING:   UpdatePlaying(game);  break;
        case SCREEN_GAME_OVER: UpdateGameOver(game); break;
    }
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

/* Draws every segment, tail first, so the head is drawn on top. */
static void DrawSnake(const Game *game)
{
    int gap = game->cellSize / 10;  /* small gap so segments look separate */
    for (int i = game->snake.length - 1; i >= 0; i--) {
        GridPos s = SnakeSegment(&game->snake, i);
        Color c = (i == 0) ? COLOR_SNAKE_HEAD : COLOR_SNAKE_BODY;
        DrawRectangle((int)game->boardOrigin.x + s.x * game->cellSize + gap,
                      (int)game->boardOrigin.y + s.y * game->cellSize + gap,
                      game->cellSize - 2 * gap, game->cellSize - 2 * gap, c);
    }
}

static void DrawGameOverOverlay(void)
{
    const char *title = "GAME OVER";
    const char *hint = "Press ENTER to restart";
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.6f));
    DrawText(title, (SCREEN_WIDTH - MeasureText(title, 60)) / 2, SCREEN_HEIGHT / 2 - 50, 60, RED);
    DrawText(hint, (SCREEN_WIDTH - MeasureText(hint, 24)) / 2, SCREEN_HEIGHT / 2 + 20, 24, RAYWHITE);
}

static void GameDraw(const Game *game)
{
    BeginDrawing();
    ClearBackground(COLOR_BACKGROUND);
    DrawText(TextFormat("Map: %d x %d   Length: %d",
                        game->map.width, game->map.height, game->snake.length),
             BOARD_MARGIN, 20, 24, RAYWHITE);
    DrawBoard(game);
    DrawSnake(game);
    if (game->screen == SCREEN_GAME_OVER) {
        DrawGameOverOverlay();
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
