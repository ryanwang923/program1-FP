/*
 * lighting.h - 2D lighting: the snake glows, lights up the board around
 * it and objects cast shadows.
 *
 * How it works (every frame):
 *   1. LIGHT MAP: an off-screen picture of "how bright is each pixel".
 *      It starts dark grey (the ambient light), the snake's head and body
 *      add soft white circles, and every object paints a shadow shape
 *      behind it (seen from the head) back to dark grey.
 *   2. The board is drawn normally, then the light map is drawn over it
 *      with MULTIPLY blending: white keeps the colors, grey darkens them.
 *   3. GLOW MAP: the snake's halo (soft spots of light along the body)
 *      drawn at 1/4 size; bilinear filtering smooths it when stretched.
 *      It is ADDED on top, then the snake itself is drawn over it.
 * Both maps are raylib RenderTextures stored in the Game struct.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: watching light, shadows and glow in desktop and web builds
 * on small and large maps and while the screen shakes.
 */
#ifndef LIGHTING_H
#define LIGHTING_H

#include <stdbool.h>
#include "raylib.h"

typedef struct {
    RenderTexture2D lightMap;   /* brightness, multiplied over the board */
    RenderTexture2D glowMap;    /* colored halo, added on top */
    bool ready;                 /* false if the textures could not be made */
} Lighting;

/* Creates both off-screen textures (call after InitWindow). */
void LightingInit(Lighting *light);

/* Frees both textures (call before CloseWindow). */
void LightingUnload(Lighting *light);

/* Starts drawing into `target` with the world camera scaled to the
 * texture's size; everything is cleared to `clear` first. */
void LightingBegin(RenderTexture2D target, Camera2D world, Color clear);

/* Ends LightingBegin(). */
void LightingEnd(void);

/* Draws the light map over the screen (MULTIPLY blending). */
void LightingApplyLight(const Lighting *light);

/* Draws the glow map over the screen (ADDITIVE blending). */
void LightingApplyGlow(const Lighting *light);

/* Paints the shadow that the rectangle `box` casts when lit from `source`:
 * every edge that faces AWAY from the light is stretched away from it by
 * `reach` pixels. The shadow starts `gap` pixels behind the edge, so it
 * does not darken round objects that stick out of the box. */
void LightingDrawShadow(Vector2 source, Rectangle box, float gap, float reach, Color color);

#endif /* LIGHTING_H */
