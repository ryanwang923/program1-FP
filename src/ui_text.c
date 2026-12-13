/*
 * ui_text.c - Text drawing with a TrueType font (see ui_text.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: comparing the text on every screen in desktop and web builds,
 * and by renaming the font file to test the fallback.
 */
#include "ui_text.h"
#include "config.h"

#include <stddef.h>

/* Opens the font at one pixel size. Tries the working directory first
 * (mingw32-make run, web build), then the folder above the program
 * (when build/rhythm_snake.exe is started directly). */
static Font LoadUiFont(int pixelSize)
{
    const char *path = UI_FONT_FILE;
    if (!FileExists(path)) {
        path = TextFormat("%s../%s", GetApplicationDirectory(), UI_FONT_FILE);
    }
    if (!FileExists(path)) {
        return GetFontDefault();
    }
    /* NULL, 0 = load the 95 standard ASCII characters. */
    Font font = LoadFontEx(path, pixelSize, NULL, 0);
    /* Bilinear filtering: smooth edges when the text is drawn a bit
     * smaller or larger than the loaded size. */
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    return font;
}

void UiTextLoad(UiText *ui)
{
    ui->small = LoadUiFont(UI_FONT_SMALL_PX);
    ui->large = LoadUiFont(UI_FONT_LARGE_PX);
    /* If loading failed we got the built-in font back: compare textures. */
    ui->loaded = (ui->small.texture.id != GetFontDefault().texture.id);
}

void UiTextUnload(UiText *ui)
{
    if (ui->loaded) {
        UnloadFont(ui->small);
        UnloadFont(ui->large);
    }
    ui->loaded = false;
}

/* The loaded font that fits `size` best. */
static Font PickFont(const UiText *ui, float size)
{
    if (!ui->loaded) {
        return GetFontDefault();
    }
    return (size <= UI_FONT_SMALL_PX) ? ui->small : ui->large;
}

/* A little space between letters makes small text easier to read. */
static float Spacing(float size)
{
    return size * 0.04f;
}

void UiDrawText(const UiText *ui, const char *text, float x, float y, float size, Color color)
{
    DrawTextEx(PickFont(ui, size), text, (Vector2){ x, y }, size, Spacing(size), color);
}

float UiMeasureText(const UiText *ui, const char *text, float size)
{
    return MeasureTextEx(PickFont(ui, size), text, size, Spacing(size)).x;
}

void UiDrawTextCentered(const UiText *ui, const char *text, float y, float size, Color color)
{
    float x = (SCREEN_WIDTH - UiMeasureText(ui, text, size)) / 2.0f;
    UiDrawText(ui, text, x, y, size, color);
}
