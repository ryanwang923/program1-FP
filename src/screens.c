/*
 * screens.c - Map size input screen and end-of-round prompt (see screens.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling for desktop and web; typing valid and invalid
 * sizes (4, 41, empty, 5 x 40) and using both menu options.
 */
#include "screens.h"
#include "config.h"
#include "draw.h"
#include "gameplay.h"
#include "ui_text.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COLOR_TITLE      (Color){ 140, 255, 120, 255 }
#define COLOR_FIELD      (Color){ 34, 40, 58, 255 }
#define COLOR_FIELD_ON   (Color){ 70, 200, 90, 255 }
#define COLOR_DIM_TEXT   (Color){ 150, 160, 180, 255 }

/* ---------- Small drawing helpers ---------- */

static void DrawCentered(const Game *game, const char *text, int y, int size, Color color)
{
    UiDrawTextCentered(&game->text, text, (float)y, (float)size, color);
}

/* Screen rectangle of input field 0 (width) or 1 (height). */
static Rectangle FieldRect(int index)
{
    return (Rectangle){ SCREEN_WIDTH / 2.0f - 160 + index * 180, 300, 140, 70 };
}

/* ---------- Audio offset calibration ---------- */

/* [ and ] change the audio offset: if taps feel "late" even when they
 * are on the beat you hear, the sound reaches you later than computed
 * (speaker / browser delay), so increase the offset. */
static void AdjustOffset(Game *game, int key)
{
    float *offset = &game->rhythm.offsetMs;
    if (key == KEY_LEFT_BRACKET)  *offset -= OFFSET_STEP_MS;
    if (key == KEY_RIGHT_BRACKET) *offset += OFFSET_STEP_MS;
    if (*offset < -OFFSET_LIMIT_MS) *offset = -OFFSET_LIMIT_MS;
    if (*offset > OFFSET_LIMIT_MS)  *offset = OFFSET_LIMIT_MS;
}

static void DrawOffsetLine(const Game *game, int y)
{
    DrawCentered(game, TextFormat("Audio offset: %+.0f ms   ( [ and ] to adjust if taps feel early / late )",
                            game->rhythm.offsetMs), y, 18, COLOR_DIM_TEXT);
}

/* ---------- Map size input ---------- */

void ScreensOpenMapInput(Game *game)
{
    MapInput *in = &game->mapInput;
    /* First time: pre-fill the defaults. Later: keep what was typed. */
    if (in->text[0][0] == '\0' && in->text[1][0] == '\0') {
        snprintf(in->text[0], sizeof in->text[0], "%d", DEFAULT_MAP_WIDTH);
        snprintf(in->text[1], sizeof in->text[1], "%d", DEFAULT_MAP_HEIGHT);
    }
    in->active = 0;
    in->replaceOnType = true;
    in->error[0] = '\0';
    game->screen = SCREEN_MAP_INPUT;
}

/* Stores an error message to show under the input fields. */
static void SetError(MapInput *in, const char *message)
{
    snprintf(in->error, sizeof in->error, "%s", message);
}

/* Converts a typed field to a number; returns -1 if it is empty. */
static int FieldValue(const char *text)
{
    return (text[0] == '\0') ? -1 : atoi(text);
}

/* Replaces the old map with a new one of the chosen size (malloc'd
 * again, because the size may be different) and starts a round. */
static void StartGameWithSize(Game *game, int width, int height)
{
    MapDestroy(&game->map);
    if (!MapCreate(&game->map, width, height) || !GameplayStartRound(game)) {
        SetError(&game->mapInput, "Out of memory, try a smaller map");
        game->screen = SCREEN_MAP_INPUT;
        return;
    }
    DrawComputeLayout(game);
}

/* Checks both fields; starts the game or sets an error message. */
static void ConfirmMapInput(Game *game)
{
    MapInput *in = &game->mapInput;
    int width = FieldValue(in->text[0]);
    int height = FieldValue(in->text[1]);

    if (width < 0 || height < 0) {
        SetError(in, "Please enter both width and height");
    } else if (width < MAP_MIN_SIZE || height < MAP_MIN_SIZE) {
        snprintf(in->error, sizeof in->error, "Each side must be at least %d", MAP_MIN_SIZE);
    } else if (width > MAP_MAX_SIZE || height > MAP_MAX_SIZE) {
        snprintf(in->error, sizeof in->error, "Each side can be at most %d", MAP_MAX_SIZE);
    } else {
        StartGameWithSize(game, width, height);
    }
}

void ScreensUpdateMapInput(Game *game)
{
    MapInput *in = &game->mapInput;
    char *field = in->text[in->active];
    int len = (int)strlen(field);

    /* Typed characters: only digits are accepted. */
    int ch = GetCharPressed();
    while (ch != 0) {
        if (ch >= '0' && ch <= '9') {
            /* Right after selecting a field, the first digit replaces the
             * old value, so the player does not have to delete it first. */
            if (in->replaceOnType) {
                field[0] = '\0';
                len = 0;
                in->replaceOnType = false;
            }
            if (len < MAP_INPUT_DIGITS) {
                field[len++] = (char)ch;
                field[len] = '\0';
            }
            in->error[0] = '\0';
        }
        ch = GetCharPressed();
    }

    /* Control keys. */
    int key = GetKeyPressed();
    while (key != 0) {
        switch (key) {
            case KEY_BACKSPACE:
                if (len > 0) field[--len] = '\0';
                in->replaceOnType = false;
                break;
            case KEY_TAB: case KEY_UP: case KEY_DOWN: case KEY_LEFT: case KEY_RIGHT:
                in->active = 1 - in->active;    /* toggle between the two fields */
                in->replaceOnType = true;
                field = in->text[in->active];
                len = (int)strlen(field);
                break;
            case KEY_ENTER: case KEY_KP_ENTER:
                ConfirmMapInput(game);
                return;
            case KEY_LEFT_BRACKET: case KEY_RIGHT_BRACKET:
                AdjustOffset(game, key);
                break;
            default:
                break;
        }
        key = GetKeyPressed();
    }

    /* Clicking a field selects it. */
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        for (int i = 0; i < 2; i++) {
            if (CheckCollisionPointRec(GetMousePosition(), FieldRect(i))) {
                in->active = i;
                in->replaceOnType = true;
            }
        }
    }
}

static void DrawField(const Game *game, int index, const char *label)
{
    const MapInput *in = &game->mapInput;
    const UiText *ui = &game->text;
    Rectangle r = FieldRect(index);
    bool active = (in->active == index);
    DrawRectangleRec(r, COLOR_FIELD);
    DrawRectangleLinesEx(r, 3, active ? COLOR_FIELD_ON : COLOR_DIM_TEXT);

    const char *text = in->text[index];
    float w = UiMeasureText(ui, text, 46);
    UiDrawText(ui, text, r.x + (r.width - w) / 2, r.y + 12, 46, RAYWHITE);
    /* Blinking cursor in the active field. */
    if (active && ((int)(GetTime() * 2) % 2 == 0)) {
        DrawRectangle((int)(r.x + (r.width + w) / 2) + 4, (int)r.y + 16, 3, 40, RAYWHITE);
    }

    float lw = UiMeasureText(ui, label, 22);
    UiDrawText(ui, label, r.x + (r.width - lw) / 2, r.y - 32, 22, COLOR_DIM_TEXT);
}

void ScreensDrawMapInput(const Game *game)
{
    const MapInput *in = &game->mapInput;
    DrawCentered(game, "RHYTHM SNAKE", 110, 72, COLOR_TITLE);
    DrawCentered(game, "Move to the beat. Eat. Grow. Survive.", 195, 24, COLOR_DIM_TEXT);

    DrawField(game, 0, "WIDTH");
    DrawField(game, 1, "HEIGHT");
    DrawCentered(game, "x", 315, 40, COLOR_DIM_TEXT);

    DrawCentered(game, TextFormat("Choose the map size (%d - %d each)", MAP_MIN_SIZE, MAP_MAX_SIZE),
                 400, 22, COLOR_DIM_TEXT);
    if (in->error[0] != '\0') {
        DrawCentered(game, in->error, 440, 24, RED);
    }

    DrawCentered(game, "Type numbers   TAB / arrows: switch field   ENTER: start", 500, 20, RAYWHITE);
    DrawCentered(game, "In game:  W A S D to turn - tap ON THE BEAT for combo points   P / ESC: pause",
                 535, 20, RAYWHITE);
    DrawCentered(game, "Every W/A/S/D press counts as a tap, even straight ahead.", 565, 18, COLOR_DIM_TEXT);
    DrawOffsetLine(game, 620);
    if (game->highScore > 0) {
        DrawCentered(game, TextFormat("High score: %d", game->highScore), 660, 22, GOLD);
    }
}

/* ---------- Pause ---------- */

void ScreensUpdatePaused(Game *game)
{
    int key = GetKeyPressed();
    while (key != 0) {
        switch (key) {
            case KEY_P: case KEY_ESCAPE: case KEY_ENTER: case KEY_SPACE:
                GameplaySetPaused(game, false);
                return;
            case KEY_Q:
                GameplayQuitRound(game);
                ScreensOpenMapInput(game);
                return;
            case KEY_LEFT_BRACKET: case KEY_RIGHT_BRACKET:
                AdjustOffset(game, key);
                break;
            default:
                break;
        }
        key = GetKeyPressed();
    }
}

void ScreensDrawPaused(const Game *game)
{
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.6f));
    DrawCentered(game, "PAUSED", 240, 64, RAYWHITE);
    DrawCentered(game, "P / ESC / ENTER: resume      Q: quit to the map screen", 340, 22, RAYWHITE);
    DrawOffsetLine(game, 400);
}

/* ---------- End of round: New Game / Quit ---------- */

static void ChooseMenuOption(Game *game)
{
    if (game->menuSelection == 0) {
        ScreensOpenMapInput(game);          /* New Game */
        return;
    }
#if defined(PLATFORM_WEB)
    game->screen = SCREEN_GOODBYE;          /* a web page cannot close itself */
#else
    game->quitRequested = true;             /* leaves the main loop in main() */
#endif
}

void ScreensUpdateRoundEnd(Game *game)
{
    /* Right after the round ends, throw away the queued keys: they were
     * meant for the snake, not for this menu. */
    if (GetTime() - game->roundEndTime < MENU_INPUT_DELAY_S) {
        while (GetKeyPressed() != 0) { }
        return;
    }
    int key = GetKeyPressed();
    while (key != 0) {
        switch (key) {
            case KEY_W: case KEY_UP:   game->menuSelection = 0; break;
            case KEY_S: case KEY_DOWN: game->menuSelection = 1; break;
            case KEY_N: game->menuSelection = 0; ChooseMenuOption(game); return;
            case KEY_Q: game->menuSelection = 1; ChooseMenuOption(game); return;
            case KEY_ENTER: case KEY_KP_ENTER: case KEY_SPACE:
                ChooseMenuOption(game);
                return;
            default: break;
        }
        key = GetKeyPressed();
    }
}

static void DrawMenuOption(const Game *game, const char *text, int y, bool selected)
{
    float size = 34;
    float w = UiMeasureText(&game->text, text, size);
    float x = (SCREEN_WIDTH - w) / 2;
    if (selected) {
        Rectangle box = { x - 44, y - 8, w + 88, size + 16 };
        DrawRectangleRounded(box, 0.4f, 8, Fade(COLOR_FIELD_ON, 0.35f));
        UiDrawText(&game->text, ">", x - 32, y, size, RAYWHITE);
    }
    UiDrawText(&game->text, text, x, y, size, selected ? RAYWHITE : COLOR_DIM_TEXT);
}

void ScreensDrawRoundEnd(const Game *game)
{
    bool won = (game->screen == SCREEN_WIN);
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.7f));
    const Rhythm *r = &game->rhythm;
    DrawCentered(game, won ? "YOU WIN!" : "GAME OVER", 110, 72, won ? GOLD : RED);
    if (!won) {
        const char *cause = "";
        if (game->crashCause == CRASH_WALL)     cause = "You hit the wall";
        if (game->crashCause == CRASH_OBSTACLE) cause = "You hit an obstacle";
        if (game->crashCause == CRASH_SELF)     cause = "You bit yourself";
        DrawCentered(game, cause, 188, 24, COLOR_DIM_TEXT);
    }
    DrawCentered(game, TextFormat("SCORE  %d", game->score), 225, 40, RAYWHITE);
    if (game->newHighScore) {
        DrawCentered(game, "NEW HIGH SCORE!", 355, 28, GOLD);
    } else {
        DrawCentered(game, TextFormat("High score: %d", game->highScore), 355, 22, COLOR_DIM_TEXT);
    }
    DrawCentered(game, TextFormat("Level %d / %d    Food %d / %d    Length %d",
                            game->level, game->levelsToWin, game->foodEaten, game->foodTarget,
                            game->snake.length),
                 285, 22, COLOR_DIM_TEXT);
    DrawCentered(game, TextFormat("Perfect %d    Good %d    Miss %d    Best combo %d",
                            r->perfects, r->goods, r->misses, r->maxCombo),
                 318, 22, COLOR_DIM_TEXT);

    DrawMenuOption(game, "New Game", 400, game->menuSelection == 0);
    DrawMenuOption(game, "Quit", 460, game->menuSelection == 1);
    DrawCentered(game, "W / S to choose, ENTER to confirm  (N / Q shortcuts)", 560, 20, COLOR_DIM_TEXT);
}

/* ---------- Goodbye (web) ---------- */

void ScreensUpdateGoodbye(Game *game)
{
    if (IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        ScreensOpenMapInput(game);
    }
}

void ScreensDrawGoodbye(const Game *game)
{
    (void)game;
    DrawCentered(game, "Thanks for playing!", 280, 56, COLOR_TITLE);
    DrawCentered(game, "You can close this tab now.", 370, 26, RAYWHITE);
    DrawCentered(game, "Press ENTER to play again", 420, 22, COLOR_DIM_TEXT);
}
