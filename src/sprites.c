/*
 * sprites.c - Procedural drawings of food, gems and stones (see sprites.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: looking at every object in the desktop and web builds,
 * at small (40 x 40) and large (5 x 5) map sizes.
 */
#include "sprites.h"

#include <math.h>

/* Colors (macros, not global variables) */
#define APPLE_DARK    (Color){ 175, 25, 45, 255 }
#define APPLE_LIGHT   (Color){ 255, 95, 100, 255 }
#define APPLE_GLOW    (Color){ 255, 70, 80, 255 }
#define STEM_BROWN    (Color){ 105, 70, 40, 255 }
#define LEAF_GREEN    (Color){ 90, 200, 90, 255 }
#define LEAF_DARK     (Color){ 50, 140, 60, 255 }
#define GEM_LIGHT     (Color){ 255, 244, 180, 255 }
#define GEM_MID_LIGHT (Color){ 255, 214, 90, 255 }
#define GEM_MID       (Color){ 240, 170, 40, 255 }
#define GEM_DARK      (Color){ 185, 115, 20, 255 }
#define STONE_SIDE    (Color){ 58, 62, 84, 255 }
#define STONE_TOP     (Color){ 102, 108, 136, 255 }
#define STONE_TOP_HI  (Color){ 128, 134, 164, 255 }
#define STONE_CRACK   (Color){ 70, 74, 98, 255 }
#define ROCK_DARK     (Color){ 92, 62, 44, 255 }
#define ROCK_MID      (Color){ 130, 90, 62, 255 }
#define ROCK_LIGHT    (Color){ 168, 124, 88, 255 }
#define ICE_DARK      (Color){ 90, 160, 210, 255 }
#define ICE_MID       (Color){ 150, 215, 245, 255 }
#define ICE_LIGHT     (Color){ 225, 248, 255, 255 }
#define TRUNK_BROWN   (Color){ 92, 60, 38, 255 }
#define LEAVES_DARK   (Color){ 190, 72, 38, 255 }
#define LEAVES_MID    (Color){ 230, 120, 45, 255 }
#define LEAVES_LIGHT  (Color){ 250, 178, 70, 255 }
#define BASALT_DARK   (Color){ 70, 58, 62, 255 }
#define BASALT_MID    (Color){ 104, 88, 92, 255 }
#define BASALT_LIGHT  (Color){ 140, 122, 124, 255 }
#define LIZARD_SKIN   (Color){ 232, 210, 150, 255 }
#define LIZARD_SPOT   (Color){ 200, 172, 112, 255 }
#define LIZARD_FRILL  (Color){ 214, 186, 120, 255 }
#define LIZARD_LINE   (Color){ 96, 72, 44, 255 }
#define LIZARD_MOUTH  (Color){ 240, 128, 158, 255 }
#define LIZARD_THROAT (Color){ 196, 74, 108, 255 }
#define LIZARD_BLUSH  (Color){ 255, 150, 150, 255 }
#define LAVA_ORANGE   (Color){ 255, 120, 30, 255 }
#define LAVA_YELLOW   (Color){ 255, 220, 90, 255 }

void SpriteShadow(Vector2 center, float radiusX, float radiusY, float alpha)
{
    DrawEllipse((int)center.x, (int)center.y, radiusX, radiusY, Fade(BLACK, alpha));
}

void SpriteTriangle(Vector2 a, Vector2 b, Vector2 c, Color color)
{
    /* One of the two orders is counter-clockwise and gets drawn;
     * the other one is skipped by raylib (back-face culling). */
    DrawTriangle(a, b, c, color);
    DrawTriangle(a, c, b, color);
}

/* A pseudo-random number 0..1 from a cell position and a salt. The same
 * cell always gives the same numbers, so each obstacle has its own shape
 * that does not change between frames (no rand() state is used). */
static float CellRandom(int x, int y, unsigned int salt)
{
    unsigned int h = ((unsigned int)x * 73856093u) ^ ((unsigned int)y * 19349663u) ^ (salt * 83492791u);
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return (float)(h % 1000u) / 1000.0f;
}

/* A soft round glow, added on top of what is already drawn
 * (additive blending makes it look like light). */
static void Glow(Vector2 center, float radius, Color color, float alpha)
{
    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleGradient(center, radius, Fade(color, alpha), Fade(color, 0.0f));
    EndBlendMode();
}

void SpriteApple(Vector2 center, float cs, float pulse)
{
    float r = cs * (0.29f + 0.04f * pulse);
    Vector2 p = { center.x, center.y - cs * 0.05f * pulse };    /* small hop on the beat */

    Glow(center, cs * 0.75f, APPLE_GLOW, 0.18f + 0.22f * pulse);
    SpriteShadow((Vector2){ center.x, center.y + r * 0.95f }, r * 0.85f, r * 0.28f, 0.35f);

    /* Body: two overlapping circles give the apple its wide shape,
     * a gradient circle on top makes it look round (lit from top-left). */
    DrawCircleV((Vector2){ p.x - r * 0.22f, p.y + r * 0.05f }, r * 0.85f, APPLE_DARK);
    DrawCircleV((Vector2){ p.x + r * 0.22f, p.y + r * 0.05f }, r * 0.85f, APPLE_DARK);
    DrawCircleGradient((Vector2){ p.x - r * 0.2f, p.y - r * 0.2f }, r * 0.85f,
                       APPLE_LIGHT, Fade(APPLE_DARK, 0.0f));

    /* Stem and leaf */
    Vector2 stemBase = { p.x, p.y - r * 0.6f };
    Vector2 stemTop = { p.x + r * 0.12f, p.y - r * 1.1f };
    DrawLineEx(stemBase, stemTop, fmaxf(2.0f, cs * 0.06f), STEM_BROWN);
    Vector2 leafTip = { stemTop.x + r * 0.65f, stemTop.y - r * 0.05f };
    Vector2 leafMid = { (stemTop.x + leafTip.x) / 2, (stemTop.y + leafTip.y) / 2 };
    SpriteTriangle(stemTop, leafTip, (Vector2){ leafMid.x, leafMid.y - r * 0.22f }, LEAF_GREEN);
    SpriteTriangle(stemTop, leafTip, (Vector2){ leafMid.x, leafMid.y + r * 0.16f }, LEAF_DARK);

    /* Shine */
    DrawEllipse((int)(p.x - r * 0.4f), (int)(p.y - r * 0.3f), r * 0.2f, r * 0.13f, Fade(WHITE, 0.8f));
}

void SpriteGem(Vector2 center, float cs, float pulse, double beat)
{
    float bob = sinf((float)beat * PI) * cs * 0.05f;   /* floats up and down */
    Vector2 p = { center.x, center.y - cs * 0.04f + bob };
    float h = cs * 0.40f;

    /* Spinning around the vertical axis: the gem looks narrower when it
     * is seen from the side (|cos| of the angle), half a turn per beat. */
    float angle = (float)beat * PI;
    float turn = cosf(angle);
    float w = cs * 0.34f * (0.3f + 0.7f * fabsf(turn));

    Glow(center, cs * 0.85f, GEM_MID_LIGHT, 0.25f + 0.25f * pulse);
    SpriteShadow((Vector2){ center.x, center.y + cs * 0.38f }, cs * 0.24f, cs * 0.07f, 0.35f);

    Vector2 top = { p.x, p.y - h }, bottom = { p.x, p.y + h };
    Vector2 left = { p.x - w, p.y - h * 0.15f }, right = { p.x + w, p.y - h * 0.15f };
    /* Four facets; the light and dark sides swap as the gem turns. */
    bool front = (turn > 0.0f);
    SpriteTriangle(top, left, p, front ? GEM_LIGHT : GEM_MID_LIGHT);
    SpriteTriangle(top, p, right, front ? GEM_MID_LIGHT : GEM_LIGHT);
    SpriteTriangle(left, bottom, p, front ? GEM_MID : GEM_DARK);
    SpriteTriangle(p, bottom, right, front ? GEM_DARK : GEM_MID);

    /* Sparkle: a small four-pointed star that flashes on the beat. */
    float s = cs * (0.06f + 0.12f * pulse);
    Vector2 star = { p.x + w * 0.45f, p.y - h * 0.55f };
    DrawLineEx((Vector2){ star.x - s, star.y }, (Vector2){ star.x + s, star.y }, 2.0f, WHITE);
    DrawLineEx((Vector2){ star.x, star.y - s }, (Vector2){ star.x, star.y + s }, 2.0f, WHITE);
}

void SpriteStone(Rectangle cell, int x, int y)
{
    float cs = cell.width;
    float inset = cs * 0.07f;
    Rectangle s = { cell.x + inset, cell.y + inset, cs - 2 * inset, cs - 2 * inset };

    /* Shadow, dark side (the front face) and the lighter top face. */
    DrawRectangleRounded((Rectangle){ s.x + cs * 0.05f, s.y + cs * 0.08f, s.width, s.height },
                         0.3f, 6, Fade(BLACK, 0.45f));
    DrawRectangleRounded(s, 0.3f, 6, STONE_SIDE);
    Rectangle topFace = { s.x, s.y, s.width, s.height * 0.8f };
    DrawRectangleRounded(topFace, 0.3f, 6, STONE_TOP);
    DrawRectangleRounded((Rectangle){ s.x + s.width * 0.12f, s.y + s.height * 0.08f,
                                      s.width * 0.6f, s.height * 0.12f },
                         1.0f, 4, STONE_TOP_HI);

    /* Cracks. A simple hash of the cell position decides the shape, so
     * every stone looks different but never changes between frames. */
    unsigned int hash = ((unsigned int)x * 73856093u) ^ ((unsigned int)y * 19349663u);
    if (cs < 14.0f || hash % 3 == 0) {
        return;                         /* some stones have no crack */
    }
    float f1 = (float)(hash % 100) / 100.0f;
    float f2 = (float)((hash / 100) % 100) / 100.0f;
    Vector2 c0 = { topFace.x + topFace.width * (0.25f + 0.5f * f1), topFace.y + topFace.height * 0.25f };
    Vector2 c1 = { c0.x + topFace.width * (f2 - 0.5f) * 0.4f, topFace.y + topFace.height * 0.55f };
    Vector2 c2 = { c1.x + topFace.width * 0.18f, topFace.y + topFace.height * 0.85f };
    float thick = fmaxf(1.0f, cs * 0.04f);
    DrawLineEx(c0, c1, thick, STONE_CRACK);
    DrawLineEx(c1, c2, thick, STONE_CRACK);
}

/* Canyon: a round, lumpy boulder made of three overlapping circles,
 * shaded dark at the bottom and light at the top-left. */
static void SpriteBoulder(Rectangle cell, int x, int y)
{
    float cs = cell.width;
    Vector2 c = { cell.x + cs / 2, cell.y + cs * 0.55f };
    float r = cs * 0.34f;
    float lean = (CellRandom(x, y, 1) - 0.5f) * cs * 0.12f;    /* each rock leans differently */

    SpriteShadow((Vector2){ c.x + cs * 0.05f, c.y + r * 0.75f }, r * 1.2f, r * 0.35f, 0.45f);
    Vector2 parts[3] = { { c.x - r * 0.45f + lean, c.y + r * 0.1f },
                         { c.x + r * 0.45f + lean, c.y + r * 0.15f },
                         { c.x + lean * 0.5f, c.y - r * 0.3f } };
    for (int i = 0; i < 3; i++) DrawCircleV(parts[i], r * 0.78f, ROCK_DARK);
    for (int i = 0; i < 3; i++) DrawCircleV((Vector2){ parts[i].x - r * 0.08f, parts[i].y - r * 0.1f },
                                            r * 0.66f, ROCK_MID);
    DrawCircleV((Vector2){ parts[2].x - r * 0.2f, parts[2].y - r * 0.25f }, r * 0.3f, ROCK_LIGHT);
    /* a small pebble next to it */
    float side = (CellRandom(x, y, 2) < 0.5f) ? -1.0f : 1.0f;
    DrawCircleV((Vector2){ c.x + side * r * 1.05f, c.y + r * 0.55f }, r * 0.2f, ROCK_DARK);
}

/* Frozen lake: a cluster of three ice shards. Each shard is two triangles
 * (a light left face and a darker right face), so it looks faceted. */
static void SpriteIce(Rectangle cell, int x, int y)
{
    float cs = cell.width;
    Vector2 base = { cell.x + cs / 2, cell.y + cs * 0.82f };

    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleGradient((Vector2){ base.x, base.y - cs * 0.3f }, cs * 0.55f,
                       Fade(ICE_MID, 0.18f), Fade(ICE_MID, 0.0f));
    EndBlendMode();
    SpriteShadow((Vector2){ base.x, base.y }, cs * 0.36f, cs * 0.09f, 0.4f);

    /* offsets, heights and widths of the three shards (back to front) */
    float dx[3] = { -0.2f, 0.2f, 0.0f };
    float height[3] = { 0.5f, 0.45f, 0.68f };
    float width[3] = { 0.13f, 0.12f, 0.16f };
    for (int i = 0; i < 3; i++) {
        float h = cs * height[i] * (0.85f + 0.3f * CellRandom(x, y, 10u + (unsigned int)i));
        float w = cs * width[i];
        float tilt = (CellRandom(x, y, 20u + (unsigned int)i) - 0.5f) * cs * 0.15f + dx[i] * cs * 0.4f;
        Vector2 b = { base.x + dx[i] * cs, base.y - cs * 0.02f * i };
        Vector2 tip = { b.x + tilt, b.y - h };
        Vector2 left = { b.x - w, b.y - h * 0.15f }, right = { b.x + w, b.y - h * 0.15f };
        Vector2 bottom = { b.x, b.y };
        SpriteTriangle(left, tip, bottom, ICE_LIGHT);
        SpriteTriangle(bottom, tip, right, ICE_MID);
        DrawLineEx(left, tip, 1.5f, ICE_DARK);
        DrawLineEx(tip, right, 1.5f, ICE_DARK);
    }
}

/* Autumn forest: a tree with a trunk and a round orange crown. */
static void SpriteTree(Rectangle cell, int x, int y)
{
    float cs = cell.width;
    Vector2 c = { cell.x + cs / 2, cell.y + cs / 2 };
    float r = cs * 0.3f;
    float sway = (CellRandom(x, y, 3) - 0.5f) * cs * 0.08f;

    SpriteShadow((Vector2){ c.x + cs * 0.06f, c.y + cs * 0.36f }, cs * 0.34f, cs * 0.1f, 0.45f);
    DrawRectangleRec((Rectangle){ c.x - cs * 0.06f, c.y, cs * 0.12f, cs * 0.36f }, TRUNK_BROWN);

    Vector2 crown = { c.x + sway, c.y - cs * 0.1f };
    Vector2 parts[3] = { { crown.x - r * 0.55f, crown.y + r * 0.2f },
                         { crown.x + r * 0.55f, crown.y + r * 0.2f },
                         { crown.x, crown.y - r * 0.35f } };
    for (int i = 0; i < 3; i++) DrawCircleV(parts[i], r * 0.75f, LEAVES_DARK);
    for (int i = 0; i < 3; i++) DrawCircleV((Vector2){ parts[i].x - r * 0.08f, parts[i].y - r * 0.1f },
                                            r * 0.6f, LEAVES_MID);
    DrawCircleV((Vector2){ parts[2].x - r * 0.25f, parts[2].y - r * 0.2f }, r * 0.28f, LEAVES_LIGHT);
    /* a few falling-leaf dots */
    for (int i = 0; i < 2; i++) {
        Vector2 leaf = { crown.x + (CellRandom(x, y, 30u + (unsigned int)i) - 0.5f) * cs * 0.9f,
                         c.y + cs * (0.15f + 0.2f * CellRandom(x, y, 40u + (unsigned int)i)) };
        DrawCircleV(leaf, fmaxf(1.0f, cs * 0.035f), LEAVES_MID);
    }
}

/* Volcano: a dark basalt rock with glowing cracks that pulse on the beat. */
static void SpriteLava(Rectangle cell, int x, int y, float pulse)
{
    float cs = cell.width;
    Vector2 c = { cell.x + cs / 2, cell.y + cs * 0.52f };
    float r = cs * 0.44f;

    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleGradient(c, cs * 0.75f, Fade(LAVA_ORANGE, 0.15f + 0.25f * pulse), Fade(LAVA_ORANGE, 0.0f));
    EndBlendMode();
    SpriteShadow((Vector2){ c.x + cs * 0.04f, c.y + r * 0.7f }, r * 1.15f, r * 0.3f, 0.5f);

    /* An irregular 6-cornered rock: corner distances come from CellRandom. */
    Vector2 corners[6];
    for (int i = 0; i < 6; i++) {
        float a = (float)i / 6.0f * 2.0f * PI;
        float d = r * (0.82f + 0.18f * CellRandom(x, y, 50u + (unsigned int)i));
        corners[i] = (Vector2){ c.x + cosf(a) * d, c.y + sinf(a) * d * 0.9f };
    }
    /* Corners 0..2 point down (y grows downward): darker lower half. */
    for (int i = 0; i < 6; i++) {
        SpriteTriangle(c, corners[i], corners[(i + 1) % 6], (i < 3) ? BASALT_DARK : BASALT_MID);
    }
    /* Light rim along the top edges. */
    for (int i = 3; i < 6; i++) {
        DrawLineEx(corners[i], corners[(i + 1) % 6], fmaxf(1.5f, cs * 0.04f), BASALT_LIGHT);
    }

    /* Glowing cracks from the middle towards three corners. */
    Color glow = (pulse > 0.5f) ? LAVA_YELLOW : LAVA_ORANGE;
    float thick = fmaxf(1.5f, cs * 0.05f);
    for (int i = 0; i < 6; i += 2) {
        Vector2 mid = { (c.x + corners[i].x) / 2 + cs * 0.04f, (c.y + corners[i].y) / 2 };
        DrawLineEx(c, mid, thick, glow);
        DrawLineEx(mid, (Vector2){ c.x + (corners[i].x - c.x) * 0.8f, c.y + (corners[i].y - c.y) * 0.8f },
                   thick * 0.7f, LAVA_ORANGE);
    }
    DrawCircleV(c, thick * 1.2f, glow);
}

void SpriteObstacle(ObstacleKind kind, Rectangle cell, int x, int y, float scale, float pulse)
{
    if (scale <= 0.01f) {
        return;
    }
    /* Shrink the cell around its centre for the pop-in animation. */
    float size = cell.width * scale;
    Rectangle r = { cell.x + (cell.width - size) / 2, cell.y + (cell.height - size) / 2, size, size };
    switch (kind) {
        case OBSTACLE_BOULDER: SpriteBoulder(r, x, y);      break;
        case OBSTACLE_ICE:     SpriteIce(r, x, y);          break;
        case OBSTACLE_TREE:    SpriteTree(r, x, y);         break;
        case OBSTACLE_LAVA:    SpriteLava(r, x, y, pulse);  break;
        default:               SpriteStone(r, x, y);        break;
    }
}
/* ---------- Lizard head ---------- */

/* A point given in the head's own coordinates: `along` the moving
 * direction and `across` it (to the right of it), in cell sizes. */
static Vector2 HeadPoint(Vector2 c, Vector2 fwd, float size, float along, float across)
{
    Vector2 side = { -fwd.y, fwd.x };
    return (Vector2){ c.x + (fwd.x * along + side.x * across) * size,
                      c.y + (fwd.y * along + side.y * across) * size };
}

/* An ellipse stretched `along` the moving direction and `across` it.
 * The direction is always up / down / left / right, so swapping the two
 * radii is enough to turn it. */
static void HeadEllipse(Vector2 p, Vector2 fwd, float along, float across, Color color)
{
    bool horizontal = fabsf(fwd.x) > 0.5f;
    DrawEllipse((int)p.x, (int)p.y, horizontal ? along : across, horizontal ? across : along, color);
}

void SpriteLizardHead(Vector2 c, Vector2 fwd, float size, float mouthOpen, bool blink)
{
    float s = size;
    float line = fmaxf(1.5f, s * 0.045f);

    /* Beard frill: a fan of spikes around the back half of the head.
     * Angle 180 degrees = straight backwards. */
    for (int i = 0; i < 9; i++) {
        float a = (100.0f + 20.0f * (float)i) * DEG2RAD;
        float da = 9.0f * DEG2RAD;
        Vector2 tip   = HeadPoint(c, fwd, s, cosf(a) * 0.66f, sinf(a) * 0.66f);
        Vector2 left  = HeadPoint(c, fwd, s, cosf(a - da) * 0.38f, sinf(a - da) * 0.38f);
        Vector2 right = HeadPoint(c, fwd, s, cosf(a + da) * 0.38f, sinf(a + da) * 0.38f);
        SpriteTriangle(left, tip, right, LIZARD_FRILL);
        DrawLineEx(left, tip, line * 0.8f, LIZARD_LINE);
        DrawLineEx(tip, right, line * 0.8f, LIZARD_LINE);
    }

    /* Head = round back part + wide snout. Outline circles first, skin on
     * top, so the dark line only shows around the outside. */
    Vector2 back = HeadPoint(c, fwd, s, -0.02f, 0.0f);
    Vector2 snout = HeadPoint(c, fwd, s, 0.2f, 0.0f);
    DrawCircleV(back, s * 0.43f + line, LIZARD_LINE);
    HeadEllipse(snout, fwd, s * 0.3f + line, s * 0.36f + line, LIZARD_LINE);
    DrawCircleV(back, s * 0.43f, LIZARD_SKIN);
    HeadEllipse(snout, fwd, s * 0.3f, s * 0.36f, LIZARD_SKIN);

    /* Little spikes over the eyes and darker spots on the back of the head. */
    for (int k = -1; k <= 1; k += 2) {
        Vector2 b1 = HeadPoint(c, fwd, s, -0.12f, 0.36f * k);
        Vector2 b2 = HeadPoint(c, fwd, s, 0.04f, 0.4f * k);
        Vector2 tip = HeadPoint(c, fwd, s, -0.1f, 0.55f * k);
        SpriteTriangle(b1, tip, b2, LIZARD_SKIN);
        DrawLineEx(b1, tip, line * 0.8f, LIZARD_LINE);
        DrawLineEx(tip, b2, line * 0.8f, LIZARD_LINE);
        DrawCircleV(HeadPoint(c, fwd, s, -0.22f, 0.13f * k), s * 0.05f, LIZARD_SPOT);
    }
    DrawCircleV(HeadPoint(c, fwd, s, -0.28f, 0.0f), s * 0.06f, LIZARD_SPOT);

    /* Mouth at the front of the snout: a wide pink oval when open,
     * otherwise a smiling line. */
    if (mouthOpen > 0.08f) {
        Vector2 m = HeadPoint(c, fwd, s, 0.3f, 0.0f);
        float along = s * (0.05f + 0.12f * mouthOpen), across = s * 0.27f;
        HeadEllipse(m, fwd, along + line, across + line, LIZARD_LINE);
        HeadEllipse(m, fwd, along, across, LIZARD_MOUTH);
        HeadEllipse(HeadPoint(c, fwd, s, 0.3f + 0.03f * mouthOpen, 0.0f), fwd,
                    along * 0.5f, across * 0.55f, LIZARD_THROAT);
    } else {
        Vector2 l = HeadPoint(c, fwd, s, 0.3f, -0.24f), m = HeadPoint(c, fwd, s, 0.4f, 0.0f);
        Vector2 r = HeadPoint(c, fwd, s, 0.3f, 0.24f);
        DrawLineEx(l, m, line, LIZARD_LINE);
        DrawLineEx(m, r, line, LIZARD_LINE);
    }

    /* Rosy cheeks */
    for (int k = -1; k <= 1; k += 2) {
        DrawCircleV(HeadPoint(c, fwd, s, 0.16f, 0.3f * k), s * 0.06f, Fade(LIZARD_BLUSH, 0.6f));
    }

    /* Small dark eyes with a glint (a short line when blinking). */
    for (int k = -1; k <= 1; k += 2) {
        Vector2 eye = HeadPoint(c, fwd, s, 0.04f, 0.22f * k);
        if (blink) {
            DrawLineEx(HeadPoint(c, fwd, s, 0.04f, 0.16f * k), HeadPoint(c, fwd, s, 0.04f, 0.28f * k),
                       line, LIZARD_LINE);
            continue;
        }
        DrawCircleV(eye, s * 0.07f, LIZARD_LINE);
        DrawCircleV((Vector2){ eye.x - s * 0.02f, eye.y - s * 0.025f }, fmaxf(1.0f, s * 0.025f), WHITE);
    }
}