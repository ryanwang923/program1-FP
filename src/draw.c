/*
 * draw.c - Drawing of the board, snake, food and HUD (see draw.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: visual inspection in desktop and web builds.
 */
#include "draw.h"
#include "config.h"

/* ---------- Colors (macros, not global variables) ---------- */
#define COLOR_GRID_LIGHT  (Color){ 34, 40, 58, 255 }
#define COLOR_GRID_DARK   (Color){ 28, 33, 48, 255 }
#define COLOR_SNAKE_HEAD  (Color){ 140, 255, 120, 255 }
#define COLOR_SNAKE_BODY  (Color){ 70, 200, 90, 255 }
#define COLOR_FOOD        (Color){ 255, 80, 90, 255 }
#define COLOR_BOOSTER     (Color){ 255, 200, 60, 255 }
#define COLOR_OBSTACLE    (Color){ 95, 100, 125, 255 }
#define COLOR_OBSTACLE_HI (Color){ 135, 140, 165, 255 }

void DrawComputeLayout(Game *game)
{
    int availableW = SCREEN_WIDTH - 2 * BOARD_MARGIN;
    int availableH = SCREEN_HEIGHT - HUD_HEIGHT - FOOTER_HEIGHT - 2 * BOARD_MARGIN;

    int sizeByWidth = availableW / game->map.width;
    int sizeByHeight = availableH / game->map.height;
    game->cellSize = (sizeByWidth < sizeByHeight) ? sizeByWidth : sizeByHeight;

    int boardW = game->cellSize * game->map.width;
    int boardH = game->cellSize * game->map.height;
    int areaH = SCREEN_HEIGHT - HUD_HEIGHT - FOOTER_HEIGHT;
    game->boardOrigin.x = (float)((SCREEN_WIDTH - boardW) / 2);
    game->boardOrigin.y = (float)(HUD_HEIGHT + (areaH - boardH) / 2);
}

/* Pixel position of the top-left corner of cell (x, y). */
static Vector2 CellToScreen(const Game *game, float x, float y)
{
    return (Vector2){ game->boardOrigin.x + x * game->cellSize,
                      game->boardOrigin.y + y * game->cellSize };
}

/* Checkerboard background plus the static content of each cell. */
static void DrawBoard(const Game *game)
{
    float cs = (float)game->cellSize;
    for (int y = 0; y < game->map.height; y++) {
        for (int x = 0; x < game->map.width; x++) {
            Vector2 p = CellToScreen(game, (float)x, (float)y);
            Color c = ((x + y) % 2 == 0) ? COLOR_GRID_LIGHT : COLOR_GRID_DARK;
            DrawRectangleV(p, (Vector2){ cs, cs }, c);

            Vector2 center = { p.x + cs / 2, p.y + cs / 2 };
            switch (MapGet(&game->map, x, y)) {
                case CELL_FOOD:
                    DrawCircleV(center, cs * 0.32f, COLOR_FOOD);
                    break;
                case CELL_BOOSTER_FOOD:
                    DrawPoly(center, 4, cs * 0.40f, 45.0f, COLOR_BOOSTER);
                    break;
                case CELL_OBSTACLE: {
                    Rectangle r = { p.x + 1, p.y + 1, cs - 2, cs - 2 };
                    DrawRectangleRec(r, COLOR_OBSTACLE);
                    DrawRectangleLinesEx(r, cs > 16 ? 3.0f : 1.0f, COLOR_OBSTACLE_HI);
                    break;
                }
                default:
                    break;
            }
        }
    }
}

/* Draws every segment, tail first, so the head is drawn on top. */
static void DrawSnake(const Game *game)
{
    /* Blink while frozen after using an extra life. */
    bool frozen = game->lastHalfBeat < game->boosters.freezeUntilHalfBeat;
    if (frozen && ((int)(GetTime() * 10) % 2 == 0)) {
        return;
    }
    int gap = game->cellSize / 10;  /* small gap so segments look separate */
    for (int i = game->snake.length - 1; i >= 0; i--) {
        GridPos s = SnakeSegment(&game->snake, i);
        Vector2 p = CellToScreen(game, (float)s.x, (float)s.y);
        Color c = (i == 0) ? COLOR_SNAKE_HEAD : COLOR_SNAKE_BODY;
        DrawRectangle((int)p.x + gap, (int)p.y + gap,
                      game->cellSize - 2 * gap, game->cellSize - 2 * gap, c);
    }
}

static void DrawHud(const Game *game)
{
    DrawText(TextFormat("Food: %d / %d", game->foodEaten, game->foodTarget),
             BOARD_MARGIN, 24, 28, RAYWHITE);
    DrawText(TextFormat("Length: %d", game->snake.length),
             BOARD_MARGIN + 260, 24, 28, RAYWHITE);
    DrawText(TextFormat("Lives: %d", game->boosters.extraLives),
             BOARD_MARGIN + 460, 24, 28, COLOR_FOOD);
    if (BoosterSpeedActive(&game->boosters, game->rhythm.beat)) {
        DrawText("SPEED x2", BOARD_MARGIN + 640, 24, 28, COLOR_BOOSTER);
    }

    /* "Got ..." banner for two beats after picking up a booster. */
    const Boosters *b = &game->boosters;
    if (b->hasLastPickup && game->rhythm.beat - b->lastPickupBeat < 2.0) {
        const char *text = TextFormat("+ %s", BoosterName(b->lastType));
        int w = MeasureText(text, 40);
        DrawText(text, (SCREEN_WIDTH - w) / 2, HUD_HEIGHT - 10, 40, COLOR_BOOSTER);
    }
}

/* A frame around the board that flashes on every beat. */
static void DrawBeatFrame(const Game *game)
{
    float pulse = RhythmPulse(&game->rhythm);
    float pad = 4.0f + 6.0f * pulse;
    Rectangle r = { game->boardOrigin.x - pad, game->boardOrigin.y - pad,
                    game->cellSize * game->map.width + 2 * pad,
                    game->cellSize * game->map.height + 2 * pad };
    DrawRectangleLinesEx(r, 3.0f, Fade(COLOR_SNAKE_HEAD, 0.25f + 0.75f * pulse));
}

/* "3, 2, 1, GO!" during the count-in bar. */
static void DrawCountIn(const Game *game)
{
    double beat = game->rhythm.beat;
    if (beat < 0.0 || beat >= COUNT_IN_BEATS + 0.75) {
        return;
    }
    int beatIndex = (int)beat;
    int left = COUNT_IN_BEATS - 1 - beatIndex;      /* 3, 2, 1, then GO */
    const char *text = (left > 0) ? TextFormat("%d", left) : "GO!";
    if (beatIndex >= COUNT_IN_BEATS) text = "GO!";
    int size = (int)(90 + 50 * RhythmPulse(&game->rhythm));
    int w = MeasureText(text, size);
    DrawText(text, (SCREEN_WIDTH - w) / 2, SCREEN_HEIGHT / 2 - size / 2, size,
             Fade(RAYWHITE, 0.9f));
}

void DrawPlayfield(const Game *game)
{
    DrawBeatFrame(game);
    DrawBoard(game);
    DrawSnake(game);
    DrawHud(game);
    if (game->screen == SCREEN_PLAYING) {
        DrawCountIn(game);
    }
}
