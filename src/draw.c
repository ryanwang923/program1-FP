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
}

void DrawPlayfield(const Game *game)
{
    DrawBoard(game);
    DrawSnake(game);
    DrawHud(game);
}
