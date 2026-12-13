/*
 * effects.c - Particle bursts and screen shake (see effects.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: visual inspection while eating food, picking up boosters
 * and crashing, in desktop and web builds.
 */
#include "effects.h"

#include <math.h>
#include <string.h>

#define SHAKE_DECAY  8.0f       /* how fast the shake calms down (per second) */
#define GRAVITY      300.0f     /* particles fall slightly (pixels / s^2) */
#define SPARKLE_RISE 18.0f      /* sparkles float upwards (pixels / s) */
#define COLOR_SPARKLE      (Color){ 255, 222, 70, 255 }
#define COLOR_SPARKLE_CORE (Color){ 255, 252, 220, 255 }

/* Random float in [min, max] using raylib's random generator. */
static float RandomRange(float min, float max)
{
    return min + (max - min) * (float)GetRandomValue(0, 10000) / 10000.0f;
}

void EffectsReset(Effects *fx)
{
    memset(fx, 0, sizeof(Effects));
}

void EffectsBurst(Effects *fx, Vector2 center, Color color, int count, float speed)
{
    for (int i = 0; i < MAX_PARTICLES && count > 0; i++) {
        Particle *p = &fx->particles[i];
        if (p->life > 0.0f) {
            continue;               /* slot in use */
        }
        float angle = RandomRange(0.0f, 6.2832f);
        float s = RandomRange(0.3f, 1.0f) * speed;
        p->pos = center;
        p->vel = (Vector2){ cosf(angle) * s, sinf(angle) * s };
        p->maxLife = p->life = RandomRange(0.35f, 0.8f);
        p->size = RandomRange(2.0f, 5.0f);
        p->color = color;
        count--;
    }
}

void EffectsSparkles(Effects *fx, Vector2 center, float radius, float size, int count)
{
    for (int i = 0; i < MAX_SPARKLES && count > 0; i++) {
        Sparkle *sp = &fx->sparkles[i];
        if (sp->life > 0.0f) {
            continue;               /* slot in use */
        }
        /* Random spot in a ring around the centre (not on top of it). */
        float angle = RandomRange(0.0f, 6.2832f);
        float dist = RandomRange(0.55f, 1.0f) * radius;
        sp->pos = (Vector2){ center.x + cosf(angle) * dist, center.y + sinf(angle) * dist };
        sp->delay = 0.06f * (float)count;            /* they appear one by one */
        sp->maxLife = sp->life = RandomRange(0.55f, 0.8f);
        sp->size = RandomRange(0.7f, 1.2f) * size;
        count--;
    }
}

void EffectsShake(Effects *fx, float amount)
{
    if (amount > fx->shake) {
        fx->shake = amount;
    }
}

void EffectsUpdate(Effects *fx, float dt)
{
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &fx->particles[i];
        if (p->life <= 0.0f) continue;
        p->life -= dt;
        p->vel.y += GRAVITY * dt;
        p->vel.x *= 0.98f;
        p->pos.x += p->vel.x * dt;
        p->pos.y += p->vel.y * dt;
    }

    for (int i = 0; i < MAX_SPARKLES; i++) {
        Sparkle *sp = &fx->sparkles[i];
        if (sp->life <= 0.0f) continue;
        if (sp->delay > 0.0f) {             /* not visible yet */
            sp->delay -= dt;
            continue;
        }
        sp->life -= dt;
        sp->pos.y -= SPARKLE_RISE * dt;
    }

    /* Shake: a random offset whose size decays exponentially. */
    fx->shake *= expf(-SHAKE_DECAY * dt);
    if (fx->shake < 0.3f) fx->shake = 0.0f;
    fx->shakeOffset = (Vector2){ RandomRange(-fx->shake, fx->shake),
                                 RandomRange(-fx->shake, fx->shake) };
}

/* A four-pointed star: four thin triangles from the centre to the tips.
 * Each triangle is drawn in both vertex orders because raylib skips
 * triangles whose corners are given clockwise. */
static void DrawStar4(Vector2 c, float r, Color color)
{
    float w = r * 0.28f;                    /* half-width at the centre */
    Vector2 tips[4] = { { c.x, c.y - r }, { c.x + r, c.y }, { c.x, c.y + r }, { c.x - r, c.y } };
    Vector2 sides[4] = { { c.x + w, c.y }, { c.x, c.y + w }, { c.x - w, c.y }, { c.x, c.y - w } };
    for (int i = 0; i < 4; i++) {
        Vector2 a = sides[i], b = sides[(i + 2) % 4];   /* the two sides across this tip */
        DrawTriangle(a, tips[i], b, color);
        DrawTriangle(b, tips[i], a, color);
    }
}

void EffectsDraw(const Effects *fx)
{
    /* Sparkles: grow quickly, then twinkle (size wobbles) and shrink away. */
    for (int i = 0; i < MAX_SPARKLES; i++) {
        const Sparkle *sp = &fx->sparkles[i];
        if (sp->life <= 0.0f || sp->delay > 0.0f) continue;
        float age = 1.0f - sp->life / sp->maxLife;      /* 0 -> 1 */
        float grow = fminf(1.0f, age / 0.2f);
        float shrink = fminf(1.0f, (1.0f - age) / 0.4f);
        float twinkle = 1.0f + 0.15f * sinf(age * 30.0f);
        float r = sp->size * grow * shrink * twinkle;
        DrawStar4(sp->pos, r, COLOR_SPARKLE);
        DrawStar4(sp->pos, r * 0.5f, COLOR_SPARKLE_CORE);
    }

    for (int i = 0; i < MAX_PARTICLES; i++) {
        const Particle *p = &fx->particles[i];
        if (p->life <= 0.0f) continue;
        float t = p->life / p->maxLife;     /* 1 -> 0 over the lifetime */
        DrawCircleV(p->pos, p->size * t + 1.0f, Fade(p->color, t));
    }
}
