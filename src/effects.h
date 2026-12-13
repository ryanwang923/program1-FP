/*
 * effects.h - "Game feel": particle bursts and screen shake.
 *
 * Particles live in a fixed-size array inside the Effects struct (which
 * is part of the Game struct), so no extra allocation is needed. A
 * particle with life <= 0 is a free slot.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: visual inspection while eating food, picking up boosters
 * and crashing, in desktop and web builds.
 */
#ifndef EFFECTS_H
#define EFFECTS_H

#include "raylib.h"

#define MAX_PARTICLES 256
#define MAX_SPARKLES  24

/* A four-pointed star that pops up, twinkles and fades (shown after eating). */
typedef struct {
    Vector2 pos;        /* pixels */
    float delay;        /* seconds before it appears */
    float life;         /* seconds left; <= 0 means unused */
    float maxLife;
    float size;         /* radius of the star's points, in pixels */
} Sparkle;

typedef struct {
    Vector2 pos;        /* pixels */
    Vector2 vel;        /* pixels per second */
    float life;         /* seconds left; <= 0 means unused */
    float maxLife;
    float size;
    Color color;
} Particle;

typedef struct {
    Particle particles[MAX_PARTICLES];
    Sparkle sparkles[MAX_SPARKLES];
    float shake;        /* current shake strength in pixels, decays to 0 */
    Vector2 shakeOffset;/* offset applied to the board this frame */
} Effects;

void EffectsReset(Effects *fx);

/* Spawns `count` particles flying out of `center` in random directions. */
void EffectsBurst(Effects *fx, Vector2 center, Color color, int count, float speed);

/* Pops `count` twinkling stars at random spots around `center`, at most
 * `radius` pixels away, one after another. */
void EffectsSparkles(Effects *fx, Vector2 center, float radius, float size, int count);

/* Starts a screen shake (the stronger of the current and new one wins). */
void EffectsShake(Effects *fx, float amount);

/* Moves particles and calms the shake. Call once per frame. */
void EffectsUpdate(Effects *fx, float dt);

void EffectsDraw(const Effects *fx);

#endif /* EFFECTS_H */
