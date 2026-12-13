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
