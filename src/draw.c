/*
 * draw.c - Drawing of the board, snake, food and HUD (see draw.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: visual inspection in desktop and web builds.
 */
#include "draw.h"
#include "config.h"

#include <math.h>

/* ---------- Colors (macros, not global variables) ---------- */
#define COLOR_GRID_LIGHT  (Color){ 34, 40, 58, 255 }
#define COLOR_GRID_DARK   (Color){ 28, 33, 48, 255 }
#define COLOR_SNAKE_HEAD  (Color){ 140, 255, 120, 255 }
#define COLOR_SNAKE_BODY  (Color){ 70, 200, 90, 255 }
#define COLOR_FOOD        (Color){ 255, 80, 90, 255 }
#define COLOR_BOOSTER     (Color){ 255, 200, 60, 255 }
#define COLOR_OBSTACLE    (Color){ 95, 100, 125, 255 }
#define COLOR_OBSTACLE_HI (Color){ 135, 140, 165, 255 }
#define COLOR_LABEL       (Color){ 150, 160, 180, 255 }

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

/* A small heart made of two circles and a triangle. */
static void DrawHeart(float x, float y, float size, Color color)
{
    float r = size * 0.27f;
    DrawCircleV((Vector2){ x - r, y }, r, color);
    DrawCircleV((Vector2){ x + r, y }, r, color);
    DrawTriangle((Vector2){ x - 2 * r, y + r * 0.3f }, (Vector2){ x, y + size * 0.62f },
                 (Vector2){ x + 2 * r, y + r * 0.3f }, color);
}

/* Label in small grey letters with a value below it. */
static void DrawStat(const char *label, const char *value, int x, Color valueColor)
{
    DrawText(label, x, 12, 18, COLOR_LABEL);
    DrawText(value, x, 34, 34, valueColor);
}

static void DrawHud(const Game *game)
{
    const Rhythm *r = &game->rhythm;
    DrawStat("SCORE", TextFormat("%d", game->score), BOARD_MARGIN, RAYWHITE);
    DrawStat("LEVEL", TextFormat("%d  (%.0f BPM)", game->level, r->bpm), BOARD_MARGIN + 190, RAYWHITE);

    /* Food progress bar */
    int barX = BOARD_MARGIN + 430, barW = 170;
    DrawText(TextFormat("FOOD %d / %d", game->foodEaten, game->foodTarget), barX, 12, 18, COLOR_LABEL);
    DrawRectangle(barX, 42, barW, 18, COLOR_GRID_LIGHT);
    DrawRectangle(barX, 42, barW * game->foodEaten / game->foodTarget, 18, COLOR_FOOD);

    /* Combo and multiplier */
    int multiplier = RhythmMultiplier(r);
    Color comboColor = (multiplier >= 4) ? COLOR_BOOSTER : (multiplier >= 2 ? COLOR_SNAKE_HEAD : RAYWHITE);
    DrawStat("COMBO", TextFormat("%d  x%d", r->combo, multiplier), BOARD_MARGIN + 630, comboColor);

    /* Extra lives as hearts */
    DrawText("LIVES", SCREEN_WIDTH - BOARD_MARGIN - 110, 12, 18, COLOR_LABEL);
    for (int i = 0; i < MAX_EXTRA_LIVES; i++) {
        Color c = (i < game->boosters.extraLives) ? COLOR_FOOD : COLOR_GRID_LIGHT;
        DrawHeart((float)(SCREEN_WIDTH - BOARD_MARGIN - 95 + i * 34), 46, 26, c);
    }
}

/* Short messages over the board: judgement, booster pickup, level-up. */
static void DrawBanners(const Game *game)
{
    double beat = game->rhythm.beat;
    int centerY = (int)game->boardOrigin.y + 10;

    /* PERFECT / GOOD / MISS fades out over 3/4 of a beat. */
    double age = beat - game->lastJudgementBeat;
    if (game->lastJudgement != JUDGE_NONE && age >= 0.0 && age < 0.75) {
        const char *text = "MISS";
        Color color = COLOR_FOOD;
        if (game->lastJudgement == JUDGE_PERFECT) { text = "PERFECT"; color = COLOR_BOOSTER; }
        if (game->lastJudgement == JUDGE_GOOD)    { text = "GOOD";    color = COLOR_SNAKE_HEAD; }
        float alpha = 1.0f - (float)(age / 0.75);
        int size = 30 + (int)(10 * alpha);
        DrawText(text, (SCREEN_WIDTH - MeasureText(text, size)) / 2, centerY, size, Fade(color, alpha));
    }

    /* Booster pickup, for two beats. */
    const Boosters *b = &game->boosters;
    if (b->hasLastPickup && beat - b->lastPickupBeat < 2.0) {
        const char *text = TextFormat("+ %s", BoosterName(b->lastType));
        DrawText(text, (SCREEN_WIDTH - MeasureText(text, 36)) / 2, centerY + 46, 36, COLOR_BOOSTER);
    }
    if (BoosterSpeedActive(b, beat)) {
        const char *text = TextFormat("SPEED x2  %.0f", b->speedUntilBeat - beat);
        DrawText(text, (SCREEN_WIDTH - MeasureText(text, 22)) / 2,
                 SCREEN_HEIGHT - FOOTER_HEIGHT - 26, 22, COLOR_BOOSTER);
    }

    /* Level-up, for two beats. */
    if (game->level > 1 && beat - game->levelUpBeat < 2.0) {
        const char *text = TextFormat("LEVEL %d!  %.0f BPM", game->level, game->rhythm.bpm);
        DrawText(text, (SCREEN_WIDTH - MeasureText(text, 48)) / 2, SCREEN_HEIGHT / 2 - 24, 48, RAYWHITE);
    }
}

/* Rhythm-game style beat bar at the bottom: ticks slide towards the
 * centre marker and reach it exactly on the beat. Press on the beat! */
static void DrawBeatBar(const Game *game)
{
    double beat = game->rhythm.beat;
    float centerX = SCREEN_WIDTH / 2.0f;
    float y = SCREEN_HEIGHT - FOOTER_HEIGHT / 2.0f;
    float spacing = 130.0f;     /* pixels per beat */
    bool speed = BoosterSpeedActive(&game->boosters, beat);

    DrawLineEx((Vector2){ centerX - 3.2f * spacing, y }, (Vector2){ centerX + 3.2f * spacing, y },
               2.0f, COLOR_GRID_LIGHT);

    /* Ticks for the next few beats (and half beats while speed is on). */
    long first = (long)floor(beat);
    for (long k = first; k <= first + 3; k++) {
        for (int half = 0; half < 2; half++) {
            if (half == 1 && !speed) continue;
            double t = k + 0.5 * half - beat;           /* beats until this tick */
            if (t < -0.05 || t > 3.0) continue;
            float dx = (float)t * spacing;
            float h = half ? 10.0f : 18.0f;
            Color c = Fade(half ? COLOR_BOOSTER : RAYWHITE, 1.0f - (float)t / 3.0f);
            DrawRectangleRec((Rectangle){ centerX - dx - 3, y - h, 6, 2 * h }, c);
            DrawRectangleRec((Rectangle){ centerX + dx - 3, y - h, 6, 2 * h }, c);
        }
    }

    /* Centre marker pulses on the beat. */
    float pulse = RhythmPulse(&game->rhythm);
    DrawCircleLinesV((Vector2){ centerX, y }, 16.0f + 6.0f * pulse, COLOR_SNAKE_HEAD);
    DrawCircleV((Vector2){ centerX, y }, 6.0f + 6.0f * pulse, Fade(COLOR_SNAKE_HEAD, 0.4f + 0.6f * pulse));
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
    /* beat 0: READY, then 3, 2, 1, and GO! when the snake starts moving. */
    int beatIndex = (int)beat;
    int left = COUNT_IN_BEATS - beatIndex;
    const char *text = "GO!";
    if (beatIndex == 0) text = "READY";
    else if (left > 0)  text = TextFormat("%d", left);
    int size = (int)(90 + 50 * RhythmPulse(&game->rhythm));
    int w = MeasureText(text, size);
    DrawText(text, (SCREEN_WIDTH - w) / 2, SCREEN_HEIGHT / 2 - size / 2, size,
             Fade(RAYWHITE, 0.6f));
}

void DrawPlayfield(const Game *game)
{
    DrawBeatFrame(game);
    DrawBoard(game);
    DrawSnake(game);
    DrawHud(game);
    DrawBeatBar(game);
    if (game->screen == SCREEN_PLAYING) {
        DrawBanners(game);
        DrawCountIn(game);
    }
}
