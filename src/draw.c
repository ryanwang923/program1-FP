/*
 * draw.c - Drawing of the board, snake, food and HUD (see draw.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: visual inspection in desktop and web builds.
 */
#include "draw.h"
#include "config.h"

#include "sprites.h"
#include "theme.h"

#include <math.h>

/* ---------- Colors (macros, not global variables) ---------- */
#define COLOR_BAR_BACK    (Color){ 33, 39, 56, 255 }
#define COLOR_SNAKE_HEAD  (Color){ 130, 235, 110, 255 }
#define COLOR_SNAKE_TAIL  (Color){ 40, 140, 80, 255 }
#define COLOR_SNAKE_LINE  (Color){ 18, 60, 35, 255 }
#define COLOR_SNAKE_SHADOW (Color){ 14, 16, 24, 255 }
#define COLOR_TONGUE      (Color){ 235, 60, 90, 255 }
#define COLOR_FOOD        (Color){ 255, 80, 90, 255 }
#define COLOR_BOOSTER     (Color){ 255, 200, 60, 255 }
#define COLOR_LABEL       (Color){ 150, 160, 180, 255 }
#define COLOR_SPEED       (Color){ 120, 230, 255, 255 }
#define COLOR_SPEED_TAIL  (Color){ 40, 110, 200, 255 }
#define COLOR_SPEED_LINE  (Color){ 15, 40, 80, 255 }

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

Vector2 DrawCellCenter(const Game *game, GridPos cell)
{
    Vector2 p = CellToScreen(game, (float)cell.x, (float)cell.y);
    return (Vector2){ p.x + game->cellSize / 2.0f, p.y + game->cellSize / 2.0f };
}

/* Mixes two colors: t = 0 gives a, t = 1 gives b. */
static Color MixColor(Color a, Color b, float t)
{
    return (Color){ (unsigned char)(a.r + (b.r - a.r) * t), (unsigned char)(a.g + (b.g - a.g) * t),
                    (unsigned char)(a.b + (b.b - a.b) * t), 255 };
}
/* 0..1: how far the change to the current level's theme has gone
 * (the board colors fade from the old theme to the new one in one beat). */
static float ThemeFade(const Game *game)
{
    float t = (float)(game->rhythm.beat - game->levelUpBeat);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return t;
}

/* Size (0..1) of the obstacle at (x, y) while the obstacles of a new
 * level pop in. They appear in a wave from the top-left corner, each one
 * growing slightly too big and settling back ("ease-out-back" curve). */
static float ObstaclePopScale(const Game *game, int x, int y)
{
    float delay = 0.6f * (float)(x + y) / (float)(game->map.width + game->map.height);
    float t = ((float)(game->rhythm.beat - game->levelUpBeat) - delay) / 0.4f;
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    float u = t - 1.0f;
    return 1.0f + 2.7f * u * u * u + 1.7f * u * u;
}

/* The board: a raised panel, a subtle checkerboard, soft shading along the
 * edges, then the objects (stones, apples, gems) on top. */
static void DrawBoard(const Game *game)
{
    float cs = (float)game->cellSize;
    float w = cs * game->map.width, h = cs * game->map.height;
    float ox = game->boardOrigin.x, oy = game->boardOrigin.y;
    float pulse = RhythmPulse(&game->rhythm);

    /* Colors of this level's theme, faded in from the previous level's. */
    LevelTheme theme = ThemeForLevel(game->level);
    LevelTheme previous = ThemeForLevel(game->level > 1 ? game->level - 1 : 1);
    float fade = ThemeFade(game);
    Color tileLight = MixColor(previous.tileLight, theme.tileLight, fade);
    Color tileDark = MixColor(previous.tileDark, theme.tileDark, fade);
    Color panel = MixColor(previous.panel, theme.panel, fade);

    /* Panel under the board, with a drop shadow. */
    DrawRectangleRounded((Rectangle){ ox - 8, oy - 2, w + 16, h + 18 }, 0.03f, 8, Fade(BLACK, 0.4f));
    DrawRectangleRounded((Rectangle){ ox - 8, oy - 8, w + 16, h + 16 }, 0.03f, 8, panel);

    for (int y = 0; y < game->map.height; y++) {
        for (int x = 0; x < game->map.width; x++) {
            Vector2 p = CellToScreen(game, (float)x, (float)y);
            Color c = ((x + y) % 2 == 0) ? tileLight : tileDark;
            DrawRectangleV(p, (Vector2){ cs, cs }, c);
        }
    }

    /* Darker edges (an "inner shadow") make the board look sunk in. */
    int edge = (int)(cs * 0.8f);
    Color dark = Fade(BLACK, 0.35f), clear = Fade(BLACK, 0.0f);
    DrawRectangleGradientV((int)ox, (int)oy, (int)w, edge, dark, clear);
    DrawRectangleGradientV((int)ox, (int)(oy + h) - edge, (int)w, edge, clear, dark);
    DrawRectangleGradientH((int)ox, (int)oy, edge, (int)h, dark, clear);
    DrawRectangleGradientH((int)(ox + w) - edge, (int)oy, edge, (int)h, clear, dark);

    /* Objects, row by row from top to bottom so lower ones overlap upper
     * ones (trees and ice are taller than one cell). */
    for (int y = 0; y < game->map.height; y++) {
        for (int x = 0; x < game->map.width; x++) {
            Vector2 p = CellToScreen(game, (float)x, (float)y);
            Vector2 center = { p.x + cs / 2, p.y + cs / 2 };
            switch (MapGet(&game->map, x, y)) {
                case CELL_FOOD:
                    SpriteApple(center, cs, pulse);
                    break;
                case CELL_BOOSTER_FOOD:
                    SpriteGem(center, cs, pulse, game->rhythm.beat);
                    break;
                case CELL_OBSTACLE:
                    SpriteObstacle(theme.obstacle, (Rectangle){ p.x, p.y, cs, cs }, x, y,
                                   ObstaclePopScale(game, x, y), pulse);
                    break;
                default:
                    break;
            }
        }
    }
}
/* Smooth movement: how far (0..1) the snake is between its previous
 * cells and its current cells. The snake really moves one whole cell
 * per step; this only animates the slide during the first half of the
 * step, with an ease-out curve (fast start, soft stop). */
static float StepProgress(const Game *game)
{
    float duration = game->lastStepDuration * 0.5f;      /* in beats */
    float t = (float)(game->rhythm.beat - game->lastStepBeat) / duration;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

/* Where segment i was BEFORE the last step. Thanks to the ring buffer
 * this is simply the next segment towards the tail (i + 1); for the tail
 * it is the slot just behind it, unless the snake grew (then the tail
 * did not move). */
static GridPos PreviousCell(const Game *game, int i)
{
    const Snake *s = &game->snake;
    bool isTail = (i == s->length - 1);
    if (isTail && (game->lastStepGrew || s->length >= s->capacity)) {
        return SnakeSegment(s, i);
    }
    return SnakeSegment(s, i + 1);
}

/* How far (in cells) the head is pushed towards the cell it is about to
 * hit: it trembles while the collision grace runs, and is stuck halfway
 * into the obstacle / wall after the crash. */
static float HeadBump(const Game *game)
{
    if (game->crashPending) {
        return 0.12f + 0.08f * sinf((float)GetTime() * 60.0f);
    }
    if (game->screen == SCREEN_GAME_OVER && game->crashCause != CRASH_NONE) {
        return 0.35f;
    }
    return 0.0f;
}

/* Interpolated pixel centre of segment i. */
static Vector2 SegmentCenter(const Game *game, int i, float progress)
{
    GridPos now = SnakeSegment(&game->snake, i);
    GridPos before = PreviousCell(game, i);
    float x = before.x * (1.0f - progress) + now.x * progress;
    float y = before.y * (1.0f - progress) + now.y * progress;
    if (i == 0) {
        float bump = HeadBump(game);
        GridPos target = game->crashPending ? SnakeNextHead(&game->snake) : game->crashCell;
        x += (target.x - now.x) * bump;
        y += (target.y - now.y) * bump;
    }
    Vector2 p = CellToScreen(game, x, y);
    return (Vector2){ p.x + game->cellSize / 2.0f, p.y + game->cellSize / 2.0f };
}


/* Body thickness at segment i: thick behind the head, thin at the tail. */
static float BodyThickness(const Game *game, int i)
{
    int last = game->snake.length - 1;
    float t = (last > 0) ? (float)i / (float)last : 0.0f;
    return game->cellSize * (0.78f - 0.34f * t);
}

/* Body color at segment i: bright near the head, darker towards the tail. */
static Color BodyColor(const Game *game, int i, bool speed)
{
    int last = game->snake.length - 1;
    float t = (last > 0) ? (float)i / (float)last : 0.0f;
    Color head = speed ? COLOR_SPEED : COLOR_SNAKE_HEAD;
    Color tail = speed ? COLOR_SPEED_TAIL : COLOR_SNAKE_TAIL;
    return MixColor(head, tail, t);
}

/* A piece of tube from a (width wa) to b (width wb): a trapezoid made of
 * two triangles, with round ends. Different widths at both ends make the
 * body taper smoothly instead of in steps. */
static void DrawTaper(Vector2 a, Vector2 b, float wa, float wb, Color color)
{
    float dx = b.x - a.x, dy = b.y - a.y;
    float len = sqrtf(dx * dx + dy * dy);
    if (len > 0.001f) {
        Vector2 n = { -dy / len, dx / len };        /* unit vector across the tube */
        Vector2 a1 = { a.x + n.x * wa / 2, a.y + n.y * wa / 2 };
        Vector2 a2 = { a.x - n.x * wa / 2, a.y - n.y * wa / 2 };
        Vector2 b1 = { b.x + n.x * wb / 2, b.y + n.y * wb / 2 };
        Vector2 b2 = { b.x - n.x * wb / 2, b.y - n.y * wb / 2 };
        SpriteTriangle(a1, a2, b1, color);
        SpriteTriangle(a2, b2, b1, color);
    }
    DrawCircleV(a, wa / 2, color);
    DrawCircleV(b, wb / 2, color);
}

/* One layer of the body: a tapered tube piece between every two
 * neighbouring segment centres, so the body is one smooth tube.
 * Called several times with different offsets / widths / colors. */
static void DrawBodyLayer(const Game *game, float progress, Vector2 offset,
                          float extraWidth, float widthScale, int colorMode, bool speed)
{
    for (int i = game->snake.length - 1; i >= 1; i--) {
        Vector2 a = SegmentCenter(game, i, progress);
        Vector2 b = SegmentCenter(game, i - 1, progress);
        a.x += offset.x; a.y += offset.y;
        b.x += offset.x; b.y += offset.y;
        float wa = BodyThickness(game, i) * widthScale + extraWidth;
        float wb = BodyThickness(game, i - 1) * widthScale + extraWidth;
        Color c = COLOR_SNAKE_SHADOW;                           /* colorMode 0 */
        if (colorMode == 1) c = speed ? COLOR_SPEED_LINE : COLOR_SNAKE_LINE;
        if (colorMode == 2) c = BodyColor(game, i, speed);
        if (colorMode == 3) c = MixColor(BodyColor(game, i, speed), WHITE, 0.3f);
        DrawTaper(a, b, wa, wb, c);
    }
}

static void DrawSnakeHead(const Game *game, Vector2 head, bool speed)
{
    const Snake *s = &game->snake;
    float cs = (float)game->cellSize;
    float pulse = RhythmPulse(&game->rhythm);
    float r = cs * (0.42f + 0.05f * pulse);       /* swells a little on the beat */

    Vector2 fwd = { 0, 0 };
    switch (s->dir) {
        case DIR_UP:    fwd = (Vector2){ 0, -1 }; break;
        case DIR_DOWN:  fwd = (Vector2){ 0, 1 };  break;
        case DIR_LEFT:  fwd = (Vector2){ -1, 0 }; break;
        case DIR_RIGHT: fwd = (Vector2){ 1, 0 };  break;
    }
    Vector2 side = { -fwd.y, fwd.x };
    Vector2 snout = { head.x + fwd.x * cs * 0.14f, head.y + fwd.y * cs * 0.14f };

    /* Tongue: flicks out on every second beat, under the head. */
    double beatPart = game->rhythm.beat - floor(game->rhythm.beat);
    if (game->rhythm.beat > 0 && (long)floor(game->rhythm.beat) % 2 == 0 && beatPart < 0.3) {
        Vector2 t0 = { head.x + fwd.x * r, head.y + fwd.y * r };
        Vector2 t1 = { t0.x + fwd.x * cs * 0.25f, t0.y + fwd.y * cs * 0.25f };
        float tw = fmaxf(1.5f, cs * 0.05f);
        DrawLineEx(t0, t1, tw, COLOR_TONGUE);
        for (int k = -1; k <= 1; k += 2) {
            Vector2 fork = { t1.x + (fwd.x + side.x * k) * cs * 0.08f,
                             t1.y + (fwd.y + side.y * k) * cs * 0.08f };
            DrawLineEx(t1, fork, tw, COLOR_TONGUE);
        }
    }

    /* Shadow, outline, then the head itself (round back + narrower snout). */
    DrawCircleV((Vector2){ head.x + cs * 0.08f, head.y + cs * 0.12f }, r, COLOR_SNAKE_SHADOW);
    Color line = speed ? COLOR_SPEED_LINE : COLOR_SNAKE_LINE;
    DrawCircleV(head, r + cs * 0.04f, line);
    DrawCircleV(snout, r * 0.82f + cs * 0.04f, line);
    Color color = speed ? COLOR_SPEED : COLOR_SNAKE_HEAD;
    DrawCircleV(head, r, color);
    DrawCircleV(snout, r * 0.82f, color);
    /* Light from the top-left: a soft highlight. */
    DrawCircleGradient((Vector2){ head.x - r * 0.3f, head.y - r * 0.3f }, r * 0.7f,
                       Fade(WHITE, 0.45f), Fade(WHITE, 0.0f));

    /* Nostrils */
    for (int k = -1; k <= 1; k += 2) {
        Vector2 n = { snout.x + fwd.x * r * 0.55f + side.x * cs * 0.07f * k,
                      snout.y + fwd.y * r * 0.55f + side.y * cs * 0.07f * k };
        DrawCircleV(n, fmaxf(1.0f, cs * 0.025f), line);
    }

    /* Eyes, with a glint. They blink for a moment every few seconds. */
    bool blink = fmod(GetTime(), 3.7) < 0.12;
    for (int k = -1; k <= 1; k += 2) {
        Vector2 eye = { head.x + fwd.x * cs * 0.06f + side.x * cs * 0.2f * k,
                        head.y + fwd.y * cs * 0.06f + side.y * cs * 0.2f * k };
        if (blink) {
            DrawLineEx((Vector2){ eye.x - side.x * cs * 0.1f, eye.y - side.y * cs * 0.1f },
                       (Vector2){ eye.x + side.x * cs * 0.1f, eye.y + side.y * cs * 0.1f },
                       fmaxf(1.5f, cs * 0.04f), line);
            continue;
        }
        DrawCircleV(eye, cs * 0.12f, RAYWHITE);
        Vector2 pupil = { eye.x + fwd.x * cs * 0.04f, eye.y + fwd.y * cs * 0.04f };
        DrawCircleV(pupil, cs * 0.07f, (Color){ 20, 20, 30, 255 });
        DrawCircleV((Vector2){ pupil.x - cs * 0.025f, pupil.y - cs * 0.025f },
                    fmaxf(1.0f, cs * 0.025f), WHITE);
    }
}

/* Draws the snake: shadow, dark outline, colored body, a lighter stripe
 * along the back (light from the top-left), a diamond pattern, and the head. */
static void DrawSnake(const Game *game)
{
    /* Blink while frozen after using an extra life. */
    bool frozen = game->lastHalfBeat < game->boosters.freezeUntilHalfBeat;
    if (frozen && ((int)(GetTime() * 10) % 2 == 0)) {
        return;
    }

    const Snake *s = &game->snake;
    float cs = (float)game->cellSize;
    float progress = StepProgress(game);
    bool speed = BoosterSpeedActive(&game->boosters, game->rhythm.beat);
    Vector2 head = SegmentCenter(game, 0, progress);

    if (speed) {        /* a glow around the head while the Speed Booster runs */
        BeginBlendMode(BLEND_ADDITIVE);
        DrawCircleGradient(head, cs * 1.2f, Fade(COLOR_SPEED, 0.35f), Fade(COLOR_SPEED, 0.0f));
        EndBlendMode();
    }

    Vector2 none = { 0, 0 };
    DrawBodyLayer(game, progress, (Vector2){ cs * 0.08f, cs * 0.12f }, 0, 1.0f, 0, speed); /* shadow */
    DrawBodyLayer(game, progress, none, cs * 0.08f, 1.0f, 1, speed);                       /* outline */
    DrawBodyLayer(game, progress, none, 0, 1.0f, 2, speed);                                /* body */
    DrawBodyLayer(game, progress, (Vector2){ -cs * 0.07f, -cs * 0.07f }, 0, 0.32f, 3, speed); /* shine */

    /* Diamond pattern on every second segment (not on the thin tail tip). */
    for (int i = 2; i < s->length - 1; i += 2) {
        Vector2 p = SegmentCenter(game, i, progress);
        Color c = MixColor(BodyColor(game, i, speed), COLOR_SNAKE_LINE, 0.45f);
        DrawPoly(p, 4, BodyThickness(game, i) * 0.2f, 0.0f, c);
    }

    DrawSnakeHead(game, head, speed);
}
/* Red marker on what the snake hit: the edge between the head and the
 * crash cell, plus a cross on the cell if it is inside the map. Shown
 * after the crash (and for 2 beats when an extra life saved the snake). */
static void DrawCrashMarker(const Game *game)
{
    if (game->crashCause == CRASH_NONE) {
        return;
    }
    bool over = (game->screen == SCREEN_GAME_OVER);
    if (!over && game->rhythm.beat - game->crashBeat > 2.0) {
        return;
    }
    float cs = (float)game->cellSize;
    float alpha = 0.55f + 0.45f * sinf((float)GetTime() * 10.0f);
    Color red = Fade((Color){ 255, 60, 70, 255 }, alpha);

    Vector2 a = DrawCellCenter(game, SnakeSegment(&game->snake, 0));
    Vector2 b = DrawCellCenter(game, game->crashCell);
    Vector2 edge = { (a.x + b.x) / 2, (a.y + b.y) / 2 };
    bool vertical = (game->crashCell.x != SnakeSegment(&game->snake, 0).x);
    Rectangle bar = vertical ? (Rectangle){ edge.x - 3, edge.y - cs / 2, 6, cs }
                             : (Rectangle){ edge.x - cs / 2, edge.y - 3, cs, 6 };
    DrawRectangleRec(bar, red);

    if (MapInBounds(&game->map, game->crashCell.x, game->crashCell.y)) {
        float h = cs * 0.32f;
        DrawLineEx((Vector2){ b.x - h, b.y - h }, (Vector2){ b.x + h, b.y + h }, 4.0f, red);
        DrawLineEx((Vector2){ b.x - h, b.y + h }, (Vector2){ b.x + h, b.y - h }, 4.0f, red);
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
static void DrawStat(const Game *game, const char *label, const char *value, int x, Color valueColor)
{
    UiDrawText(&game->text, label, (float)x, 10, 17, COLOR_LABEL);
    UiDrawText(&game->text, value, (float)x, 32, 30, valueColor);
}

static void DrawHud(const Game *game)
{
    const Rhythm *r = &game->rhythm;
    DrawStat(game, "SCORE", TextFormat("%d", game->score), BOARD_MARGIN, RAYWHITE);
    DrawStat(game, "LEVEL", TextFormat("%d / %d  (%.0f BPM)", game->level, game->levelsToWin, r->bpm),
             BOARD_MARGIN + 190, RAYWHITE);

    /* Food progress bar for the current level */
    int barX = BOARD_MARGIN + 430, barW = 170;
    int inLevel = game->foodEaten - (game->level - 1) * FOOD_PER_LEVEL;
    UiDrawText(&game->text, TextFormat("FOOD %d / %d", inLevel, FOOD_PER_LEVEL), (float)barX, 10, 17, COLOR_LABEL);
    DrawRectangle(barX, 42, barW, 18, COLOR_BAR_BACK);
    DrawRectangle(barX, 42, barW * inLevel / FOOD_PER_LEVEL, 18, COLOR_FOOD);

    /* Combo and multiplier */
    int multiplier = RhythmMultiplier(r);
    Color comboColor = (multiplier >= 4) ? COLOR_BOOSTER : (multiplier >= 2 ? COLOR_SNAKE_HEAD : RAYWHITE);
    DrawStat(game, "COMBO", TextFormat("%d  x%d", r->combo, multiplier), BOARD_MARGIN + 630, comboColor);

    /* Extra lives as hearts */
    UiDrawText(&game->text, "LIVES", SCREEN_WIDTH - BOARD_MARGIN - 110, 10, 17, COLOR_LABEL);
    for (int i = 0; i < MAX_EXTRA_LIVES; i++) {
        Color c = (i < game->boosters.extraLives) ? COLOR_FOOD : COLOR_BAR_BACK;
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
        UiDrawTextCentered(&game->text, text, (float)centerY, (float)size, Fade(color, alpha));
    }

    /* Booster pickup, for two beats. */
    const Boosters *b = &game->boosters;
    if (b->hasLastPickup && beat - b->lastPickupBeat < 2.0) {
        const char *text = TextFormat("+ %s", BoosterName(b->lastType));
        UiDrawTextCentered(&game->text, text, (float)centerY + 46, 34, COLOR_BOOSTER);
    }
    if (BoosterSpeedActive(b, beat)) {
        const char *text = TextFormat("SPEED x2  %.0f", b->speedUntilBeat - beat);
        UiDrawTextCentered(&game->text, text, SCREEN_HEIGHT - FOOTER_HEIGHT - 26, 20, COLOR_BOOSTER);
    }

    /* Level 1: its theme name above the count-in numbers. */
    if (game->level == 1 && beat < COUNT_IN_BEATS + 0.75) {
        UiDrawTextCentered(&game->text, TextFormat("LEVEL 1  -  %s", ThemeForLevel(1).name),
                           SCREEN_HEIGHT / 2 - 150, 36, COLOR_BOOSTER);
    }
    /* Level-up, for two beats: the new theme name, then the level number
     * and the new tempo. Fades out during the second beat. */
    if (game->level > 1 && beat - game->levelUpBeat < 2.0) {
        float alpha = (float)fmin(1.0, 2.0 - (beat - game->levelUpBeat));
        UiDrawTextCentered(&game->text, ThemeForLevel(game->level).name,
                           SCREEN_HEIGHT / 2 - 50, 52, Fade(RAYWHITE, alpha));
        UiDrawTextCentered(&game->text,
                           TextFormat("LEVEL %d  -  FASTER!  %.0f BPM", game->level, game->rhythm.bpm),
                           SCREEN_HEIGHT / 2 + 10, 24, Fade(COLOR_BOOSTER, alpha));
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
               2.0f, COLOR_BAR_BACK);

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
    UiDrawTextCentered(&game->text, text, (float)(SCREEN_HEIGHT / 2 - size / 2), (float)size,
                       Fade(RAYWHITE, 0.6f));
}

void DrawPlayfield(const Game *game)
{
    /* The board, snake and particles are drawn through a 2D camera whose
     * offset is the current screen-shake offset; the HUD is not shaken. */
    Camera2D camera = { 0 };
    camera.offset = game->fx.shakeOffset;
    camera.zoom = 1.0f;

    BeginMode2D(camera);
    DrawBeatFrame(game);
    DrawBoard(game);
    DrawSnake(game);
    DrawCrashMarker(game);
    EffectsDraw(&game->fx);
    EndMode2D();

    DrawHud(game);
    DrawBeatBar(game);
    if (game->screen == SCREEN_PLAYING) {
        DrawBanners(game);
        DrawCountIn(game);
    }
}
