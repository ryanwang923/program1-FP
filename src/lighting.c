/*
 * lighting.c - 2D light map, shadows and glow (see lighting.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: watching light, shadows and glow in desktop and web builds
 * on small and large maps and while the screen shakes.
 */
#include "lighting.h"
#include "config.h"
#include "sprites.h"

#include <math.h>

void LightingInit(Lighting *light)
{
    /* Smaller textures than the screen: cheaper, and the bilinear
     * filter softens the edges when they are stretched back. */
    light->lightMap = LoadRenderTexture(SCREEN_WIDTH / LIGHT_MAP_DIVIDER, SCREEN_HEIGHT / LIGHT_MAP_DIVIDER);
    light->glowMap = LoadRenderTexture(SCREEN_WIDTH / GLOW_MAP_DIVIDER, SCREEN_HEIGHT / GLOW_MAP_DIVIDER);
    SetTextureFilter(light->lightMap.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(light->glowMap.texture, TEXTURE_FILTER_BILINEAR);
    light->ready = (light->lightMap.id != 0 && light->glowMap.id != 0);
}

void LightingUnload(Lighting *light)
{
    if (light->lightMap.id != 0) UnloadRenderTexture(light->lightMap);
    if (light->glowMap.id != 0) UnloadRenderTexture(light->glowMap);
    light->ready = false;
}

void LightingBegin(RenderTexture2D target, Camera2D world, Color clear)
{
    BeginTextureMode(target);
    ClearBackground(clear);
    /* The texture is smaller than the screen: zoom the camera by the same
     * factor (the shake offset too), so everything lands in the same place. */
    float scale = (float)target.texture.width / (float)SCREEN_WIDTH;
    Camera2D camera = world;
    camera.zoom = world.zoom * scale;
    camera.offset = (Vector2){ world.offset.x * scale, world.offset.y * scale };
    BeginMode2D(camera);
}

void LightingEnd(void)
{
    EndMode2D();
    EndTextureMode();
}

/* Draws a render texture stretched over the whole screen. Render textures
 * are stored upside down in OpenGL, hence the negative source height. */
static void DrawFullScreen(RenderTexture2D target)
{
    Rectangle source = { 0, 0, (float)target.texture.width, -(float)target.texture.height };
    Rectangle dest = { 0, 0, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT };
    DrawTexturePro(target.texture, source, dest, (Vector2){ 0, 0 }, 0.0f, WHITE);
}

void LightingApplyLight(const Lighting *light)
{
    if (!light->ready) return;
    BeginBlendMode(BLEND_MULTIPLIED);   /* result = screen color x light map */
    DrawFullScreen(light->lightMap);
    EndBlendMode();
}

void LightingApplyGlow(const Lighting *light)
{
    if (!light->ready) return;
    BeginBlendMode(BLEND_ADDITIVE);     /* result = screen color + glow */
    DrawFullScreen(light->glowMap);
    EndBlendMode();
}

/* p moved `reach` pixels further away from the light source. */
static Vector2 PushAway(Vector2 source, Vector2 p, float reach)
{
    float dx = p.x - source.x, dy = p.y - source.y;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.001f) return p;
    return (Vector2){ p.x + dx / len * reach, p.y + dy / len * reach };
}

void LightingDrawShadow(Vector2 source, Rectangle box, float gap, float reach, Color color)
{
    if (CheckCollisionPointRec(source, box)) {
        return;                 /* light inside the box: no sensible shadow */
    }
    /* Corners clockwise on screen, and the outward normal of each edge
     * (edge i goes from corner i to corner i + 1). */
    Vector2 corner[4] = { { box.x, box.y }, { box.x + box.width, box.y },
                          { box.x + box.width, box.y + box.height }, { box.x, box.y + box.height } };
    Vector2 normal[4] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };

    for (int i = 0; i < 4; i++) {
        Vector2 a = corner[i], b = corner[(i + 1) % 4];
        Vector2 mid = { (a.x + b.x) / 2 - source.x, (a.y + b.y) / 2 - source.y };
        /* dot(normal, direction from the light) > 0: the edge faces away
         * from the light, so it is part of the shadow's outline. */
        if (normal[i].x * mid.x + normal[i].y * mid.y <= 0.0f) {
            continue;
        }
        Vector2 nearA = PushAway(source, a, gap), nearB = PushAway(source, b, gap);
        Vector2 farA = PushAway(source, a, reach), farB = PushAway(source, b, reach);
        SpriteTriangle(nearA, nearB, farB, color);
        SpriteTriangle(nearA, farB, farA, color);
    }
}
