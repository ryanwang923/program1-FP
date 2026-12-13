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
#define COLOR_SNAKE_HEAD  (Color){ 130, 235, 110, 255 }   /* UI accent (beat bar, frame) */
#define COLOR_BODY_HOT    (Color){ 255, 246, 222, 255 }   /* body next to the head */
#define COLOR_BODY_COOL   (Color){ 214, 196, 172, 255 }   /* body at the tail */
#define COLOR_SPEED_HOT   (Color){ 210, 248, 255, 255 }
#define COLOR_SPEED_COOL  (Color){ 90, 140, 185, 255 }
#define COLOR_GLOW        (Color){ 255, 160, 70, 255 }    /* halo around the body */
#define COLOR_GLOW_SPEED  (Color){ 70, 200, 255, 255 }
#define COLOR_LIGHT       (Color){ 255, 238, 214, 255 }   /* light thrown on the board */
#define COLOR_FOOD        (Color){ 255, 80, 90, 255 }
#define COLOR_BOOSTER     (Color){ 255, 200, 60, 255 }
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


/* Body color at segment i: glowing warm white behind the head, fading
 * to a dimmer grey-beige at the tail (cyan while the Speed Booster runs). */
static Color BodyColor(const Game *game, int i, bool speed)
{
    int last = game->snake.length - 1;
    float t = (last > 0) ? (float)i / (float)last : 0.0f;
    return speed ? MixColor(COLOR_SPEED_HOT, COLOR_SPEED_COOL, t)
                 : MixColor(COLOR_BODY_HOT, COLOR_BODY_COOL, t);
}

/* A piece of tube from a (width wa) to b (width wb): a trapezoid made of
 * two triangles, with round ends. */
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

/* The body as one tube of equal width: a piece between every two
 * neighbouring segment centres (every segment is exactly one cell long).
 * colorMode: 0 = one color, 1 = body gradient, 2 = gradient mixed with white. */
static void DrawBodyPath(const Game *game, float progress, float width, Color color,
                         int colorMode, bool speed)
{
    for (int i = game->snake.length - 1; i >= 1; i--) {
        Vector2 a = SegmentCenter(game, i, progress);
        Vector2 b = SegmentCenter(game, i - 1, progress);
        Color c = color;
        if (colorMode == 1) c = BodyColor(game, i, speed);
        if (colorMode == 2) c = MixColor(BodyColor(game, i, speed), WHITE, 0.55f);
        DrawTaper(a, b, width, width, c);
    }
}

/* Unit vector of the snake's moving direction. */
static Vector2 SnakeForward(const Game *game)
{
    switch (game->snake.dir) {
        case DIR_UP:    return (Vector2){ 0, -1 };
        case DIR_DOWN:  return (Vector2){ 0, 1 };
        case DIR_LEFT:  return (Vector2){ -1, 0 };
        default:        return (Vector2){ 1, 0 };
    }
}

/* True while the snake is hidden in its "blink" after losing a life. */
static bool SnakeHidden(const Game *game)
{
    bool frozen = game->lastHalfBeat < game->boosters.freezeUntilHalfBeat;
    return frozen && ((int)(GetTime() * 10) % 2 == 0);
}

/* How far the mouth is open (0..1). Every movement of the mouth is a
 * smooth animation, never a jump:
 *   - on every beat it opens a little and closes again (a cosine bump
 *     that starts a quarter beat early and ends a third of a beat late);
 *   - after eating it takes a big bite (opens wide and closes, half a sine);
 *   - after a crash it opens wide over a quarter second and stays open. */
static float SnakeMouthOpen(const Game *game)
{
    if (game->screen == SCREEN_GAME_OVER) {
        float t = (float)(GetTime() - game->roundEndTime) / 0.25f;
        t = fminf(1.0f, t);
        return t * t * (3.0f - 2.0f * t);           /* smoothstep 0 -> 1 */
    }
    double beat = game->rhythm.beat;
    float d = (float)(beat - floor(beat + 0.5));    /* -0.5..0.5 from the nearest beat */
    float w = (d < 0.0f) ? 0.25f : 0.33f;
    float chew = (fabsf(d) < w) ? 0.5f + 0.5f * cosf(PI * d / w) : 0.0f;

    float sinceEat = (float)(beat - game->eatBeat);
    float bite = (sinceEat >= 0.0f && sinceEat < MOUTH_BITE_BEATS)
                     ? sinf(PI * sinceEat / MOUTH_BITE_BEATS) : 0.0f;
    return fmaxf(0.55f * chew, bite);
}

/* The snake itself (drawn after the light, because it is the light
 * source): an equal-width glowing body with a hot centre line, and the
 * bearded-dragon head with its animated mouth. */
static void DrawSnake(const Game *game)
{
    if (SnakeHidden(game)) {
        return;
    }
    float cs = (float)game->cellSize;
    float progress = StepProgress(game);
    bool speed = BoosterSpeedActive(&game->boosters, game->rhythm.beat);
    float width = cs * SNAKE_BODY_WIDTH;

    DrawBodyPath(game, progress, width, WHITE, 1, speed);           /* body */
    DrawBodyPath(game, progress, width * 0.38f, WHITE, 2, speed);   /* hot centre */

    float pulse = RhythmPulse(&game->rhythm);
    bool crashed = (game->screen == SCREEN_GAME_OVER);
    float mouth = SnakeMouthOpen(game);
    bool blink = !crashed && fmod(GetTime(), 3.7) < 0.12;
    SpriteLizardHead(SegmentCenter(game, 0, progress), SnakeForward(game),
                     cs * (1.0f + 0.06f * pulse), mouth, blink);
}

/* ---------- Light and glow maps (see lighting.h) ---------- */

/* The box that casts a shadow for the object in cell (x, y), or a box of
 * width 0 if the cell is empty, and in *gap how far behind it the shadow
 * starts. Obstacles fill most of the cell; food is small and round, so
 * its shadow starts after a gap (otherwise it would darken half the apple).
 * Obstacles that are still popping in are smaller. */
static Rectangle ShadowBox(const Game *game, int x, int y, float *gap)
{
    float cs = (float)game->cellSize;
    float size = 0.0f;
    *gap = 0.0f;
    switch (MapGet(&game->map, x, y)) {
        case CELL_OBSTACLE:
            size = 0.7f * ObstaclePopScale(game, x, y);
            *gap = cs * 0.12f;
            break;
        case CELL_FOOD:
        case CELL_BOOSTER_FOOD:
            size = 0.3f;
            *gap = cs * 0.25f;
            break;
        default: break;
    }
    Vector2 c = DrawCellCenter(game, (GridPos){ x, y });
    return (Rectangle){ c.x - cs * size / 2, c.y - cs * size / 2, cs * size, cs * size };
}

/* Light map: dark grey everywhere, a big soft light at the head, shadows
 * behind every object near it, then small lights at the food and at every
 * body segment (added after the shadows, so they are never blocked). */
static void BuildLightMap(const Game *game, Camera2D camera)
{
    float cs = (float)game->cellSize;
    float progress = StepProgress(game);
    Vector2 head = SegmentCenter(game, 0, progress);
    float reach = fmaxf(cs * LIGHT_RADIUS_CELLS, LIGHT_RADIUS_MIN_PX);
    Color ambient = { LIGHT_AMBIENT, LIGHT_AMBIENT, LIGHT_AMBIENT, 255 };

    LightingBegin(game->light.lightMap, camera, ambient);

    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleGradient(head, reach, COLOR_LIGHT, Fade(COLOR_LIGHT, 0.0f));
    EndBlendMode();

    for (int y = 0; y < game->map.height; y++) {
        for (int x = 0; x < game->map.width; x++) {
            float gap;
            Rectangle box = ShadowBox(game, x, y, &gap);
            if (box.width <= 0.0f) continue;
            float dx = box.x - head.x, dy = box.y - head.y;
            if (dx * dx + dy * dy > reach * reach) continue;   /* out of the light */
            LightingDrawShadow(head, box, gap, reach, ambient);
        }
    }

    BeginBlendMode(BLEND_ADDITIVE);
    /* Food glows a little by itself, so it can be found in the dark. */
    for (int y = 0; y < game->map.height; y++) {
        for (int x = 0; x < game->map.width; x++) {
            CellType cell = MapGet(&game->map, x, y);
            if (cell == CELL_FOOD || cell == CELL_BOOSTER_FOOD) {
                DrawCircleGradient(DrawCellCenter(game, (GridPos){ x, y }), cs * 1.3f,
                                   Fade(COLOR_LIGHT, 0.55f), Fade(COLOR_LIGHT, 0.0f));
            }
        }
    }
    for (int i = 1; i < game->snake.length; i++) {
        DrawCircleGradient(SegmentCenter(game, i, progress), cs * 1.7f,
                           Fade(COLOR_LIGHT, 0.6f), Fade(COLOR_LIGHT, 0.0f));
    }
    EndBlendMode();

    /* The walls stop the light: everything outside the board's frame
     * (8 px around the board) goes back to the ambient darkness. */
    float left = game->boardOrigin.x - 8, top = game->boardOrigin.y - 8;
    float right = game->boardOrigin.x + cs * game->map.width + 8;
    float bottom = game->boardOrigin.y + cs * game->map.height + 8;
    float big = (float)(SCREEN_WIDTH + SCREEN_HEIGHT);
    DrawRectangleRec((Rectangle){ -big, -big, 3 * big, top + big }, ambient);            /* above */
    DrawRectangleRec((Rectangle){ -big, bottom, 3 * big, big }, ambient);                /* below */
    DrawRectangleRec((Rectangle){ -big, top, left + big, bottom - top }, ambient);       /* left */
    DrawRectangleRec((Rectangle){ right, top, big, bottom - top }, ambient);             /* right */

    LightingEnd();
}

/* Glow map: soft round "spots" of light (gradient circles) placed every
 * half cell along the body. They overlap, so together they form one smooth
 * halo around the whole body. The map starts black; it is later ADDED to the
 * screen, so black adds nothing and the spots add their color. */
static void BuildGlowMap(const Game *game, Camera2D camera)
{
    LightingBegin(game->light.glowMap, camera, BLACK);
    if (!SnakeHidden(game)) {
        float cs = (float)game->cellSize;
        float progress = StepProgress(game);
        bool speed = BoosterSpeedActive(&game->boosters, game->rhythm.beat);
        Color glow = speed ? COLOR_GLOW_SPEED : COLOR_GLOW;
        for (int i = game->snake.length - 1; i >= 0; i--) {
            Vector2 p = SegmentCenter(game, i, progress);
            Vector2 spots[2] = { p, p };
            if (i > 0) {                    /* halfway to the next segment */
                Vector2 q = SegmentCenter(game, i - 1, progress);
                spots[1] = (Vector2){ (p.x + q.x) / 2, (p.y + q.y) / 2 };
            }
            for (int k = 0; k < 2; k++) {
                DrawCircleGradient(spots[k], cs * 1.6f, Fade(glow, 0.28f), Fade(glow, 0.0f));
                DrawCircleGradient(spots[k], cs * 0.75f, Fade(glow, 0.4f), Fade(glow, 0.0f));
            }
        }
        Vector2 head = SegmentCenter(game, 0, progress);
        DrawCircleGradient(head, cs * 2.0f, Fade(glow, 0.45f), Fade(glow, 0.0f));
    }
    LightingEnd();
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
    bool endless = GameIsEndless(game);
    const char *level = endless
        ? TextFormat("%d / INF  (%.0f BPM)", game->level, r->bpm)       /* no last level */
        : TextFormat("%d / %d  (%.0f BPM)", game->level, game->levelsToWin, r->bpm);
    const char *label = endless ? TextFormat("LEVEL  (%s)", GameModeName(game->mode)) : "LEVEL";
    DrawStat(game, label, level, BOARD_MARGIN + 190,
             game->mode == MODE_HARDCORE ? COLOR_FOOD : RAYWHITE);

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

/* ---------- Beat bar ----------
 * Rhythm-game style bar at the bottom of the screen. Notes slide in from
 * both sides and meet the centre ring exactly on the beat: press a key
 * then. The green / gold zones around the ring are the GOOD / PERFECT
 * timing windows, drawn to scale (they widen as the music gets faster,
 * because the notes then travel more pixels per millisecond). */
#define BEAT_BAR_SPACING   120.0f   /* pixels a note travels per beat */
#define BEAT_BAR_AHEAD     3.4f     /* how many beats ahead are visible */
#define COLOR_TRACK        (Color){ 18, 22, 34, 235 }
#define COLOR_NOTE         (Color){ 225, 235, 255, 255 }

/* One note: a diamond with a soft halo and a bright core. */
static void DrawBeatNote(Vector2 c, float r, Color color, float alpha)
{
    DrawCircleV(c, r * 2.0f, Fade(color, 0.10f * alpha));
    DrawPoly(c, 4, r, 0.0f, Fade(color, alpha));
    DrawPoly(c, 4, r * 0.45f, 0.0f, Fade(RAYWHITE, 0.85f * alpha));
}

/* The notes for the next few beats (plus half beats while Speed is on).
 * Every 4th beat (the first beat of a bar) is a bigger, green note. */
static void DrawBeatNotes(const Game *game, float cx, float y, bool speed)
{
    double beat = game->rhythm.beat;
    long first = (long)floor(beat);
    for (long k = first; k <= first + 4; k++) {
        for (int half = 0; half < 2; half++) {
            if (half == 1 && !speed) continue;
            double t = k + 0.5 * half - beat;       /* beats until this note */
            if (t < 0.0 || t > BEAT_BAR_AHEAD) continue;

            float ft = (float)t;
            float alpha = fminf(1.0f, (BEAT_BAR_AHEAD - ft) / 0.7f);  /* fade in at the edges */
            float r = 6.0f + 4.0f * (1.0f - ft / BEAT_BAR_AHEAD);     /* grow when close */
            Color color = COLOR_NOTE;
            if (half) {
                color = COLOR_BOOSTER;              /* Speed half-beat step */
                r *= 0.65f;
            } else if (k % 4 == 0) {
                color = COLOR_SNAKE_HEAD;           /* first beat of a bar */
                r *= 1.3f;
            }
            float dx = ft * BEAT_BAR_SPACING;
            DrawBeatNote((Vector2){ cx - dx, y }, r, color, alpha);
            DrawBeatNote((Vector2){ cx + dx, y }, r, color, alpha);
        }
    }
}

/* Centre ring, the burst when a beat passes, and the flash of a tap. */
static void DrawBeatReceptor(const Game *game, float cx, float y, bool speed)
{
    double beat = game->rhythm.beat;
    float pulse = RhythmPulse(&game->rhythm);
    Vector2 c = { cx, y };

    Color accent = COLOR_SNAKE_HEAD;
    if (RhythmMultiplier(&game->rhythm) >= 4) accent = COLOR_BOOSTER;   /* hot combo */
    if (speed) accent = COLOR_GLOW_SPEED;

    /* A ring that grows and fades just after every beat. */
    float since = (float)(beat - floor(beat));
    if (beat >= 0.0 && since < 0.5f) {
        float k = since / 0.5f;
        float rad = 16.0f + 26.0f * k;
        DrawRing(c, rad - 2.0f, rad, 0, 360, 40, Fade(accent, 0.6f * (1.0f - k)));
    }

    /* Tap feedback: a thick ring in the judgement's colour. */
    double age = beat - game->lastJudgementBeat;
    if (game->lastJudgement != JUDGE_NONE && age >= 0.0 && age < 0.6) {
        Color jc = COLOR_FOOD;                                      /* MISS */
        if (game->lastJudgement == JUDGE_PERFECT) jc = COLOR_BOOSTER;
        if (game->lastJudgement == JUDGE_GOOD)    jc = COLOR_SNAKE_HEAD;
        float k = (float)(age / 0.6);
        float rad = 18.0f + 22.0f * k;
        DrawCircleV(c, rad, Fade(jc, 0.18f * (1.0f - k)));
        DrawRing(c, rad - 4.0f * (1.0f - k) - 1.0f, rad, 0, 360, 40, Fade(jc, 1.0f - k));
    }

    /* The ring itself, beating with the music. */
    DrawCircleV(c, 24.0f + 6.0f * pulse, Fade(accent, 0.10f + 0.15f * pulse));
    DrawRing(c, 13.0f + 3.0f * pulse, 16.0f + 4.0f * pulse, 0, 360, 40, accent);
    DrawCircleV(c, 5.0f + 4.0f * pulse, Fade(accent, 0.5f + 0.5f * pulse));
}

static void DrawBeatBar(const Game *game)
{
    double beat = game->rhythm.beat;
    float cx = SCREEN_WIDTH / 2.0f;
    float y = SCREEN_HEIGHT - FOOTER_HEIGHT / 2.0f;
    bool speed = BoosterSpeedActive(&game->boosters, beat);
    float pulse = RhythmPulse(&game->rhythm);

    /* Track: a rounded panel with an outline that flashes on the beat. */
    float halfW = BEAT_BAR_AHEAD * BEAT_BAR_SPACING + 22.0f;
    Rectangle track = { cx - halfW, y - 17.0f, 2.0f * halfW, 34.0f };
    DrawRectangleRounded(track, 1.0f, 16, COLOR_TRACK);
    DrawRectangleRoundedLinesEx(track, 1.0f, 16, 1.5f, Fade(COLOR_SNAKE_HEAD, 0.2f + 0.4f * pulse));
    DrawLineEx((Vector2){ track.x + 18.0f, y }, (Vector2){ track.x + track.width - 18.0f, y },
               1.0f, Fade(COLOR_LABEL, 0.25f));

    /* Timing windows to scale: px per ms = px per beat * beats per ms. */
    float pxPerMs = BEAT_BAR_SPACING * game->rhythm.bpm / 60000.0f;
    float good = GOOD_WINDOW_MS * pxPerMs, perfect = PERFECT_WINDOW_MS * pxPerMs;
    DrawRectangleRounded((Rectangle){ cx - good, y - 12.0f, 2.0f * good, 24.0f }, 0.6f, 8,
                         Fade(COLOR_SNAKE_HEAD, 0.14f));
    DrawRectangleRounded((Rectangle){ cx - perfect, y - 12.0f, 2.0f * perfect, 24.0f }, 0.6f, 8,
                         Fade(COLOR_BOOSTER, 0.22f));
    for (int side = -1; side <= 1; side += 2) {     /* edges of the GOOD window */
        DrawRectangleRec((Rectangle){ cx + side * good - 1.0f, y - 13.0f, 2.0f, 26.0f },
                         Fade(COLOR_SNAKE_HEAD, 0.55f));
    }

    DrawBeatNotes(game, cx, y, speed);
    DrawBeatReceptor(game, cx, y, speed);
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

/* Hard Core only: a boss-fight style greeting during the count-in.
 * A dark band with red edges opens up, "Good luck, Challenger!" zooms in
 * from big to normal size, jolts on every beat, and fades out right after
 * GO!. Everything is computed from the beat, so it is in time with the
 * music. */
static void DrawChallengerIntro(const Game *game)
{
    double beat = game->rhythm.beat;
    if (game->mode != MODE_HARDCORE || game->level != 1 ||
        beat < 0.0 || beat >= COUNT_IN_BEATS + 0.75) {
        return;
    }
    float t = (float)beat;
    float appear = fminf(1.0f, t / 0.5f);                    /* first half beat */
    appear = appear * appear * (3.0f - 2.0f * appear);       /* smoothstep */
    float fade = (t > COUNT_IN_BEATS) ? 1.0f - (t - COUNT_IN_BEATS) / 0.75f : 1.0f;
    float alpha = appear * fade;
    float pulse = RhythmPulse(&game->rhythm);

    /* The band. */
    float y = SCREEN_HEIGHT / 2.0f + 110.0f;
    float bandH = 70.0f * appear;
    DrawRectangleRec((Rectangle){ 0, y - bandH / 2, SCREEN_WIDTH, bandH }, Fade(BLACK, 0.6f * alpha));
    Color edge = Fade(COLOR_FOOD, alpha * (0.6f + 0.4f * pulse));
    DrawRectangleRec((Rectangle){ 0, y - bandH / 2, SCREEN_WIDTH, 3 }, edge);
    DrawRectangleRec((Rectangle){ 0, y + bandH / 2 - 3, SCREEN_WIDTH, 3 }, edge);

    /* The text: zooms in, then jolts sideways a little on every beat. */
    const char *text = "Good luck, Challenger!";
    float size = 46.0f * (1.0f + 0.9f * (1.0f - appear)) + 6.0f * pulse;
    float w = UiMeasureText(&game->text, text, size);
    float jolt = 5.0f * pulse * sinf(t * 37.0f);
    float x = (SCREEN_WIDTH - w) / 2.0f + jolt;
    UiDrawText(&game->text, text, x + 3, y - size / 2 + 3, size, Fade(BLACK, 0.7f * alpha)); /* shadow */
    UiDrawText(&game->text, text, x, y - size / 2, size, Fade(COLOR_FOOD, alpha));
}

void DrawPlayfield(const Game *game)
{
    /* The board, snake and particles are drawn through a 2D camera whose
     * offset is the current screen-shake offset; the HUD is not shaken. */
    Camera2D camera = { 0 };
    camera.offset = game->fx.shakeOffset;
    camera.zoom = 1.0f;

    /* 1. Off-screen: how the board is lit, and the snake's glow. */
    BuildLightMap(game, camera);
    BuildGlowMap(game, camera);

    /* 2. The board and everything on it, then the light over it. */
    BeginMode2D(camera);
    DrawBeatFrame(game);
    DrawBoard(game);
    EndMode2D();
    LightingApplyLight(&game->light);
    LightingApplyGlow(&game->light);

    /* 3. Things that give light themselves are drawn on top, unlit. */
    BeginMode2D(camera);
    DrawSnake(game);
    DrawCrashMarker(game);
    EffectsDraw(&game->fx);
    EndMode2D();

    DrawHud(game);
    DrawBeatBar(game);
    if (game->screen == SCREEN_PLAYING) {
        DrawBanners(game);
        DrawCountIn(game);
        DrawChallengerIntro(game);
    }
}
