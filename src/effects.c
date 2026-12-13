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

    /* Shake: a random offset whose size decays exponentially. */
    fx->shake *= expf(-SHAKE_DECAY * dt);
    if (fx->shake < 0.3f) fx->shake = 0.0f;
    fx->shakeOffset = (Vector2){ RandomRange(-fx->shake, fx->shake),
                                 RandomRange(-fx->shake, fx->shake) };
}

void EffectsDraw(const Effects *fx)
{
    for (int i = 0; i < MAX_PARTICLES; i++) {
        const Particle *p = &fx->particles[i];
        if (p->life <= 0.0f) continue;
        float t = p->life / p->maxLife;     /* 1 -> 0 over the lifetime */
        DrawCircleV(p->pos, p->size * t + 1.0f, Fade(p->color, t));
    }
}
