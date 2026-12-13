/*
 * sprites.h - Procedural drawings of the things on the board.
 *
 * Nothing is loaded from image files: every object is built from raylib
 * shapes (circles, triangles, rounded rectangles, gradients). The layers
 * are drawn back to front: soft shadow, glow, body, shading, highlight.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: looking at every object in the desktop and web builds,
 * at small (40 x 40) and large (5 x 5) map sizes.
 */
#ifndef SPRITES_H
#define SPRITES_H

#include "raylib.h"
#include "theme.h"

/* Normal food: a shiny red apple with a stem and a leaf.
 * `pulse` (0..1) makes it bounce on the beat. */
void SpriteApple(Vector2 center, float cellSize, float pulse);

/* Booster food: a golden gem that spins (`beat` drives the spin) and sparkles. */
void SpriteGem(Vector2 center, float cellSize, float pulse, double beat);

/* Obstacle: a stone block with a shadow, bevel and cracks.
 * (x, y) is the cell, used so each stone gets its own (fixed) cracks. */
void SpriteStone(Rectangle cell, int x, int y);

/* Any obstacle of the current level's theme (stone, boulder, ice,
 * tree or lava rock). `scale` (0..1) is used for the pop-in animation
 * when a level starts; `pulse` makes lava glow on the beat. */
void SpriteObstacle(ObstacleKind kind, Rectangle cell, int x, int y, float scale, float pulse);

/* Soft oval shadow on the ground. */
void SpriteShadow(Vector2 center, float radiusX, float radiusY, float alpha);

/* A filled triangle that is drawn whatever the order of its corners
 * (raylib only draws triangles given counter-clockwise). */
void SpriteTriangle(Vector2 a, Vector2 b, Vector2 c, Color color);

#endif /* SPRITES_H */
