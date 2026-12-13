/*
 * ui_text.h - Text drawing with a real (TrueType) font.
 *
 * The game uses Liberation Sans Bold (assets/fonts, SIL Open Font License).
 * The font is loaded twice: a small size for labels and a large size for
 * titles. Drawing picks the closer one, so text stays sharp at every size.
 * If the font file is missing, raylib's built-in font is used instead.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: comparing the text on every screen in desktop and web builds,
 * and by renaming the font file to test the fallback.
 */
#ifndef UI_TEXT_H
#define UI_TEXT_H

#include <stdbool.h>
#include "raylib.h"

typedef struct {
    Font small;     /* loaded at UI_FONT_SMALL_PX, for text up to ~30 px */
    Font large;     /* loaded at UI_FONT_LARGE_PX, for titles */
    bool loaded;    /* false: the built-in font is used */
} UiText;

/* Loads both font sizes (call after InitWindow). */
void UiTextLoad(UiText *ui);

/* Frees the fonts (call before CloseWindow). */
void UiTextUnload(UiText *ui);

/* Draws `text` with its top-left corner at (x, y); `size` is the height in pixels. */
void UiDrawText(const UiText *ui, const char *text, float x, float y, float size, Color color);

/* Width in pixels of `text` drawn at `size`. */
float UiMeasureText(const UiText *ui, const char *text, float size);

/* Draws `text` centred horizontally on the screen. */
void UiDrawTextCentered(const UiText *ui, const char *text, float y, float size, Color color);

#endif /* UI_TEXT_H */
