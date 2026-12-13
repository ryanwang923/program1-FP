/*
 * screens.c - Map size input screen and end-of-round prompt (see screens.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: compiling for desktop and web; typing valid and invalid
 * sizes (4, 41, empty, 5 x 40) and using both menu options; reading the
 * "how to play" panel against the rules in gameplay.c and booster.c.
 */
#include "screens.h"
#include "config.h"
#include "draw.h"
#include "gameplay.h"
#include "sprites.h"
#include "ui_text.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COLOR_TITLE      (Color){ 140, 255, 120, 255 }
#define COLOR_FIELD      (Color){ 34, 40, 58, 255 }
#define COLOR_FIELD_ON   (Color){ 70, 200, 90, 255 }
#define COLOR_DIM_TEXT   (Color){ 150, 160, 180, 255 }
#define COLOR_PANEL      (Color){ 26, 31, 46, 255 }
#define COLOR_SPEED_TEXT (Color){ 110, 215, 255, 255 }
#define COLOR_SHRINK_TEXT (Color){ 200, 150, 255, 255 }
#define COLOR_LIFE_TEXT  (Color){ 255, 120, 140, 255 }
#define COLOR_BOOSTER_TEXT (Color){ 255, 205, 70, 255 }
#define GUIDE_ICON_SIZE  54.0f      /* size of the food pictures in the guide */
#define GUIDE_HEIGHT     276.0f     /* height of the "how to play" panel */

/* ---------- Small drawing helpers ---------- */

static void DrawCentered(const Game *game, const char *text, int y, int size, Color color)
{
    UiDrawTextCentered(&game->text, text, (float)y, (float)size, color);
}

/* ---------- Layout of the start screen ----------
 *   left:   "1. MODE"      three mode buttons
 *   middle: description of the mode under the mouse (or the chosen one)
 *   right:  "2. MAP SIZE"  width x height fields and a START button */
#define MODE_TOP        150.0f      /* y of the first mode button */
#define MODE_STEP       44.0f       /* distance between mode buttons */

/* Screen rectangle of input field 0 (width) or 1 (height). */
static Rectangle FieldRect(int index)
{
    return (Rectangle){ 660.0f + index * 140.0f, 166, 110, 64 };
}

static Rectangle StartButtonRect(void)
{
    return (Rectangle){ 660, 240, 250, 40 };
}

/* Screen rectangle of the button of mode `index` (GameMode order). */
static Rectangle ModeButtonRect(int index)
{
    return (Rectangle){ 60, MODE_TOP + index * MODE_STEP, 230, 38 };
}

/* Colour that stands for each mode in menus and labels. */
static Color ModeColor(GameMode mode)
{
    if (mode == MODE_INFINITE) return COLOR_BOOSTER_TEXT;
    if (mode == MODE_HARDCORE) return COLOR_LIFE_TEXT;
    return COLOR_TITLE;
}

/* Name of a mode as written on its button. */
static const char *ModeButtonText(GameMode mode)
{
    if (mode == MODE_INFINITE) return "Infinite Version";
    if (mode == MODE_HARDCORE) return "Hard Core";
    return "Normal";
}

/* True if the mouse is over `r`. */
static bool MouseOver(Rectangle r)
{
    return CheckCollisionPointRec(GetMousePosition(), r);
}

/* A clickable button: rounded box, brighter when highlighted. */
static void DrawButton(const Game *game, Rectangle r, const char *text, float size,
                       bool highlighted, Color accent)
{
    DrawRectangleRounded(r, 0.35f, 8, highlighted ? Fade(accent, 0.28f) : COLOR_FIELD);
    DrawRectangleRoundedLinesEx(r, 0.35f, 8, highlighted ? 2.5f : 1.5f,
                                highlighted ? accent : Fade(COLOR_DIM_TEXT, 0.5f));
    float w = UiMeasureText(&game->text, text, size);
    UiDrawText(&game->text, text, r.x + (r.width - w) / 2, r.y + (r.height - size) / 2 - 1,
               size, highlighted ? RAYWHITE : COLOR_DIM_TEXT);
}

/* Draws `text` at `size`, or smaller if needed so it is never wider than
 * `maxWidth` (long lines shrink instead of leaving their panel). */
static void DrawFittedText(const Game *game, const char *text, float x, float y,
                           float size, float maxWidth, Color color)
{
    float w = UiMeasureText(&game->text, text, size);
    if (w > maxWidth) size *= maxWidth / w;
    UiDrawText(&game->text, text, x, y, size, color);
}

/* Shows the pointing-hand cursor while the mouse is over a button. */
static void UpdateCursor(bool overButton)
{
    SetMouseCursor(overButton ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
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
                UpdateCursor(false);
                ConfirmMapInput(game);
                return;
            case KEY_LEFT_BRACKET: case KEY_RIGHT_BRACKET:
                AdjustOffset(game, key);
                break;
            case KEY_M:
                /* Normal -> Infinite Version -> Hard Core -> Normal ... */
                game->mode = (GameMode)((game->mode + 1) % MODE_COUNT);
                break;
            default:
                break;
        }
        key = GetKeyPressed();
    }

    /* Mouse: click a mode button, a field, or START. */
    bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool overButton = false;
    for (int i = 0; i < MODE_COUNT; i++) {
        if (MouseOver(ModeButtonRect(i))) {
            overButton = true;
            if (click) game->mode = (GameMode)i;
        }
    }
    for (int i = 0; i < 2; i++) {
        if (MouseOver(FieldRect(i))) {
            overButton = true;
            if (click) {
                in->active = i;
                in->replaceOnType = true;
            }
        }
    }
    if (MouseOver(StartButtonRect())) {
        overButton = true;
        if (click) {
            UpdateCursor(false);
            ConfirmMapInput(game);
            return;
        }
    }
    UpdateCursor(overButton);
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

    float lw = UiMeasureText(ui, label, 17);
    UiDrawText(ui, label, r.x + (r.width - lw) / 2, r.y - 22, 17, COLOR_DIM_TEXT);
}

/* One line of text at (x, y) in the guide panel. */
static void GuideText(const Game *game, const char *text, float x, float y, float size, Color color)
{
    UiDrawText(&game->text, text, x, y, size, color);
}

/* A booster name in its own color followed by what it does. */
static void GuideBooster(const Game *game, const char *name, const char *effect,
                         float x, float y, Color color)
{
    GuideText(game, name, x, y, 17, color);
    GuideText(game, effect, x + UiMeasureText(&game->text, name, 17) + 10, y, 17, RAYWHITE);
}

/* "How to play" panel: the food pictures with what eating them does,
 * what ends the game, and the rhythm rules. Every number comes from
 * config.h, so the text stays correct after changing a constant. */
static void DrawGuide(const Game *game, float top)
{
    Rectangle panel = { 60, top, SCREEN_WIDTH - 120, GUIDE_HEIGHT };
    DrawRectangleRounded(panel, 0.06f, 8, COLOR_PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.06f, 8, 2.0f, COLOR_FIELD);
    GuideText(game, "HOW TO PLAY", panel.x + 24, panel.y + 12, 22, COLOR_TITLE);

    double spin = GetTime() * 0.8;                        /* gem spin */
    float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 4.0f);

    /* Left column: the two kinds of food. */
    float ix = panel.x + 50, tx = panel.x + 90, y = panel.y + 52;
    SpriteApple((Vector2){ ix, y + 22 }, GUIDE_ICON_SIZE, pulse);
    GuideText(game, "Apple", tx, y, 20, RAYWHITE);
    GuideText(game, TextFormat("+1 length,  +%d points (x combo)", SCORE_FOOD), tx, y + 25, 17, COLOR_DIM_TEXT);

    y += 72;
    SpriteGem((Vector2){ ix, y + 22 }, GUIDE_ICON_SIZE, pulse, spin);
    GuideText(game, "Golden gem", tx, y, 20, COLOR_BOOSTER_TEXT);
    GuideText(game, "+1 length and ONE random booster:", tx, y + 25, 17, COLOR_DIM_TEXT);
    GuideBooster(game, "SPEED x2", TextFormat("2 steps per beat for %d beats", SPEED_BOOST_BEATS),
                 tx, y + 54, COLOR_SPEED_TEXT);
    GuideBooster(game, "SIZE REDUCER", TextFormat("snake loses %d segments", SIZE_REDUCER_AMOUNT),
                 tx, y + 78, COLOR_SHRINK_TEXT);
    GuideBooster(game, "EXTRA LIFE", TextFormat("survive one crash (max %d)", MAX_EXTRA_LIVES),
                 tx, y + 102, COLOR_LIFE_TEXT);

    /* Right column: danger and rhythm rules. */
    float rx = panel.x + panel.width / 2 + 40, rtx = rx + 44;
    y = panel.y + 52;
    float cell = GUIDE_ICON_SIZE;
    SpriteObstacle(OBSTACLE_STONE, (Rectangle){ rx - cell / 2, y, cell, cell }, 0, 0, 1.0f, 0.0f);
    GuideText(game, "Obstacles, walls, your own body", rtx, y, 20, RAYWHITE);
    GuideText(game, "hitting one = LIFE -1", rtx, y + 25, 17, COLOR_LIFE_TEXT);
    GuideText(game, "no life left = game over", rtx, y + 45, 17, COLOR_DIM_TEXT);

    y += 72;
    GuideText(game, "W A S D  -  turn the snake", rx - 22, y, 18, RAYWHITE);
    GuideText(game, "Press ON THE BEAT: PERFECT / GOOD", rx - 22, y + 26, 18, RAYWHITE);
    GuideText(game, "builds a combo = more points", rx - 22, y + 50, 17, COLOR_DIM_TEXT);
    GuideText(game, TextFormat("%d food = next level (faster music)", FOOD_PER_LEVEL), rx - 22, y + 78, 18, RAYWHITE);
    const char *goal = "Clear every level to win!   P / ESC: pause";
    Color goalColor = COLOR_DIM_TEXT;
    if (game->mode == MODE_INFINITE) {
        goal = "Endless levels, always faster!   P / ESC: pause";
        goalColor = COLOR_BOOSTER_TEXT;
    } else if (game->mode == MODE_HARDCORE) {
        goal = TextFormat("HARD CORE: +%.0f BPM per level, score x%.1f!   P / ESC: pause",
                          HARDCORE_BPM_PER_LEVEL, HARDCORE_SCORE_MULTIPLIER);
        goalColor = COLOR_LIFE_TEXT;
    }
    /* Shrinks to fit the panel if the line is long. */
    DrawFittedText(game, goal, rx - 22, y + 104, 17, panel.x + panel.width - (rx - 22) - 14, goalColor);
}

/* The panel next to the mode buttons: what makes a mode special.
 * Shows the mode under the mouse, or the chosen mode. */
static void DrawModeDescription(const Game *game, GameMode mode)
{
    Rectangle panel = { 310, MODE_TOP, 320, 2 * MODE_STEP + 38 };
    Color accent = ModeColor(mode);
    DrawRectangleRounded(panel, 0.12f, 8, COLOR_PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.12f, 8, 1.5f, Fade(accent, 0.6f));

    /* Up to 4 lines; NULL = unused. */
    const char *lines[4] = { NULL, NULL, NULL, NULL };
    if (mode == MODE_INFINITE) {
        lines[0] = "Relaxing, but longer";
        lines[1] = "Normal speed";
        lines[2] = "Endless: no last level";
    } else if (mode == MODE_HARDCORE) {
        lines[0] = "For experts";
        lines[1] = "Much faster and more exciting,";
        lines[2] = TextFormat("with more points (score x%.1f)", HARDCORE_SCORE_MULTIPLIER);
        lines[3] = "Endless: the speed gets out of control!";
    } else {
        lines[0] = "Easy and relaxing";
        lines[1] = "Normal speed";
        lines[2] = TextFormat("Clear %d levels to WIN", LEVELS_TO_WIN);
    }
    float x = panel.x + 14, y = panel.y + 8;
    float maxWidth = panel.width - 28;
    UiDrawText(&game->text, ModeButtonText(mode), x, y, 21, accent);
    for (int i = 0; i < 4 && lines[i] != NULL; i++) {
        DrawFittedText(game, lines[i], x, y + 32 + i * 21, 17, maxWidth,
                       i == 0 ? RAYWHITE : COLOR_DIM_TEXT);
    }
}

void ScreensDrawMapInput(const Game *game)
{
    const MapInput *in = &game->mapInput;
    DrawCentered(game, "RHYTHM SNAKE", 26, 60, COLOR_TITLE);
    DrawCentered(game, "Move to the beat. Eat. Grow. Survive.", 88, 20, COLOR_DIM_TEXT);

    /* 1. Mode: buttons on the left, description in the middle. */
    UiDrawText(&game->text, "1. CHOOSE A MODE  (click or M)", 60, 116, 17, COLOR_DIM_TEXT);
    GameMode shown = game->mode;
    for (int i = 0; i < MODE_COUNT; i++) {
        Rectangle r = ModeButtonRect(i);
        bool chosen = (game->mode == (GameMode)i);
        if (MouseOver(r)) shown = (GameMode)i;      /* hover: show its description */
        DrawButton(game, r, ModeButtonText((GameMode)i), 20, chosen || MouseOver(r),
                   ModeColor((GameMode)i));
        if (chosen) DrawCircleV((Vector2){ r.x + 16, r.y + r.height / 2 }, 5, ModeColor((GameMode)i));
    }
    DrawModeDescription(game, shown);

    /* 2. Map size on the right, with a START button. */
    UiDrawText(&game->text, "2. MAP SIZE", 660, 116, 17, COLOR_DIM_TEXT);
    DrawField(game, 0, "WIDTH");
    DrawField(game, 1, "HEIGHT");
    UiDrawText(&game->text, "x", 778, 178, 34, COLOR_DIM_TEXT);
    DrawButton(game, StartButtonRect(), "START  (ENTER)", 20, MouseOver(StartButtonRect()),
               ModeColor(game->mode));

    if (in->error[0] != '\0') {
        DrawCentered(game, in->error, 290, 20, RED);
    } else {
        DrawCentered(game, TextFormat("Map size: %d - %d each side", MAP_MIN_SIZE, MAP_MAX_SIZE),
                     292, 17, COLOR_DIM_TEXT);
    }

    DrawGuide(game, 322);

    DrawCentered(game, "Type numbers    TAB: switch field    M: change mode    ENTER: start", 628, 18, COLOR_DIM_TEXT);
    DrawOffsetLine(game, 656);
    if (game->highScore > 0) {
        DrawCentered(game, TextFormat("High score: %d", game->highScore), 686, 20, GOLD);
    }
}
/* ---------- Pause ---------- */

/* Pause menu entries, top to bottom. */
#define PAUSE_RESUME    0
#define PAUSE_RESTART   1
#define PAUSE_MAIN_MENU 2

/* Clickable area of pause-menu button `index`. */
static Rectangle PauseButtonRect(int index)
{
    return (Rectangle){ SCREEN_WIDTH / 2.0f - 150, 282.0f + index * 56.0f, 300, 44 };
}

static void ChoosePauseOption(Game *game, int option)
{
    UpdateCursor(false);
    if (option == PAUSE_RESUME) {
        GameplaySetPaused(game, false);
    } else if (option == PAUSE_RESTART) {
        /* Same map size and mode, fresh snake and score. */
        GameplayQuitRound(game);
        if (!GameplayStartRound(game)) ScreensOpenMapInput(game);
    } else {
        GameplayQuitRound(game);
        ScreensOpenMapInput(game);
    }
}

void ScreensUpdatePaused(Game *game)
{
    int key = GetKeyPressed();
    while (key != 0) {
        switch (key) {
            case KEY_P: case KEY_ESCAPE:
                ChoosePauseOption(game, PAUSE_RESUME);
                return;
            case KEY_W: case KEY_UP:
                if (game->pauseSelection > PAUSE_RESUME) game->pauseSelection--;
                break;
            case KEY_S: case KEY_DOWN:
                if (game->pauseSelection < PAUSE_MAIN_MENU) game->pauseSelection++;
                break;
            case KEY_ENTER: case KEY_KP_ENTER: case KEY_SPACE:
                ChoosePauseOption(game, game->pauseSelection);
                return;
            case KEY_R:
                ChoosePauseOption(game, PAUSE_RESTART);
                return;
            case KEY_Q:
                ChoosePauseOption(game, PAUSE_MAIN_MENU);
                return;
            case KEY_LEFT_BRACKET: case KEY_RIGHT_BRACKET:
                AdjustOffset(game, key);
                break;
            default:
                break;
        }
        key = GetKeyPressed();
    }

    /* Mouse: same rules as the end-of-round menu. */
    bool moved = (GetMouseDelta().x != 0.0f || GetMouseDelta().y != 0.0f);
    bool overButton = false;
    for (int i = PAUSE_RESUME; i <= PAUSE_MAIN_MENU; i++) {
        if (!MouseOver(PauseButtonRect(i))) continue;
        overButton = true;
        if (moved) game->pauseSelection = i;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            ChoosePauseOption(game, i);
            return;
        }
    }
    UpdateCursor(overButton);
}

void ScreensDrawPaused(const Game *game)
{
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.65f));

    Color accent = ModeColor(game->mode);
    Rectangle panel = { SCREEN_WIDTH / 2.0f - 320, 150, 640, 410 };
    DrawRectangleRounded(panel, 0.08f, 8, COLOR_PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.08f, 8, 2.0f, Fade(accent, 0.7f));

    DrawCentered(game, "PAUSED", 172, 52, RAYWHITE);
    DrawCentered(game, TextFormat("%s   -   Level %d  (%.0f BPM)   -   Score %d",
                                  GameModeName(game->mode), game->level, game->rhythm.bpm,
                                  game->score),
                 236, 18, accent);

    const char *labels[3] = { "Resume", "Restart", "Main Menu" };
    for (int i = PAUSE_RESUME; i <= PAUSE_MAIN_MENU; i++) {
        DrawButton(game, PauseButtonRect(i), labels[i], 22, game->pauseSelection == i, accent);
    }

    DrawCentered(game, "ESC / P: resume     W / S + ENTER: choose     R: restart     Q: main menu",
                 460, 16, COLOR_DIM_TEXT);
    DrawOffsetLine(game, 500);
}

/* ---------- End of round: New Game / Quit ---------- */

/* End-of-round menu entries, top to bottom. The first three are in the
 * same order as GameMode, so an entry number is also its mode. */
#define MENU_NEW_GAME   0
#define MENU_INFINITE   1
#define MENU_HARDCORE   2
#define MENU_QUIT       3

#define MENU_TOP        252     /* y of the first entry */
#define MENU_STEP       38      /* distance between entries */

/* Clickable area of end-menu entry `index`. */
static Rectangle MenuOptionRect(int index)
{
    return (Rectangle){ SCREEN_WIDTH / 2.0f - 170, (float)(MENU_TOP + index * MENU_STEP - 5), 340, 36 };
}

static void ChooseMenuOption(Game *game)
{
    if (game->menuSelection != MENU_QUIT) {
        /* All modes go to the map size screen; the mode is remembered there. */
        game->mode = (GameMode)game->menuSelection;
        ScreensOpenMapInput(game);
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
            case KEY_W: case KEY_UP:
                if (game->menuSelection > MENU_NEW_GAME) game->menuSelection--;
                break;
            case KEY_S: case KEY_DOWN:
                if (game->menuSelection < MENU_QUIT) game->menuSelection++;
                break;
            case KEY_N: game->menuSelection = MENU_NEW_GAME; ChooseMenuOption(game); return;
            case KEY_I: game->menuSelection = MENU_INFINITE; ChooseMenuOption(game); return;
            case KEY_H: game->menuSelection = MENU_HARDCORE; ChooseMenuOption(game); return;
            case KEY_Q: game->menuSelection = MENU_QUIT;     ChooseMenuOption(game); return;
            case KEY_ENTER: case KEY_KP_ENTER: case KEY_SPACE:
                ChooseMenuOption(game);
                return;
            default: break;
        }
        key = GetKeyPressed();
    }

    /* Mouse: moving over an entry selects it, clicking chooses it. Only a
     * moving mouse changes the selection, so a mouse resting on the menu
     * does not fight with the W / S keys. */
    bool moved = (GetMouseDelta().x != 0.0f || GetMouseDelta().y != 0.0f);
    bool overButton = false;
    for (int i = MENU_NEW_GAME; i <= MENU_QUIT; i++) {
        if (!MouseOver(MenuOptionRect(i))) continue;
        overButton = true;
        if (moved) game->menuSelection = i;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            game->menuSelection = i;
            UpdateCursor(false);
            ChooseMenuOption(game);
            return;
        }
    }
    UpdateCursor(overButton);
}

static void DrawMenuOption(const Game *game, const char *text, int y, bool selected)
{
    float size = 26;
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
    DrawCentered(game, won ? "YOU WIN!" : "GAME OVER", 24, 60, won ? GOLD : RED);
    if (!won) {
        const char *cause = "";
        if (game->crashCause == CRASH_WALL)     cause = "You hit the wall";
        if (game->crashCause == CRASH_OBSTACLE) cause = "You hit an obstacle";
        if (game->crashCause == CRASH_SELF)     cause = "You bit yourself";
        DrawCentered(game, cause, 90, 22, COLOR_DIM_TEXT);
    }
    DrawCentered(game, TextFormat("SCORE  %d", game->score), 120, 36, RAYWHITE);
    if (GameIsEndless(game)) {
        DrawCentered(game, TextFormat("%s    Level %d  (%.0f BPM)    Food %d    Length %d",
                                GameModeName(game->mode), game->level, r->bpm,
                                game->foodEaten, game->snake.length),
                     166, 20, game->mode == MODE_HARDCORE ? COLOR_LIFE_TEXT : COLOR_BOOSTER_TEXT);
    } else {
        DrawCentered(game, TextFormat("Level %d / %d    Food %d / %d    Length %d",
                                game->level, game->levelsToWin, game->foodEaten, game->foodTarget,
                                game->snake.length),
                     166, 20, COLOR_DIM_TEXT);
    }
    DrawCentered(game, TextFormat("Perfect %d    Good %d    Miss %d    Best combo %d",
                            r->perfects, r->goods, r->misses, r->maxCombo),
                 192, 20, COLOR_DIM_TEXT);
    if (game->newHighScore) {
        DrawCentered(game, "NEW HIGH SCORE!", 220, 24, GOLD);
    } else {
        DrawCentered(game, TextFormat("High score: %d", game->highScore), 222, 20, COLOR_DIM_TEXT);
    }

    const char *entries[4] = { "New Game", "Infinite Version", "Hard Core", "Quit" };
    for (int i = MENU_NEW_GAME; i <= MENU_QUIT; i++) {
        DrawMenuOption(game, entries[i], MENU_TOP + i * MENU_STEP, game->menuSelection == i);
    }
    DrawCentered(game, "Mouse, or W / S + ENTER  (N / I / H / Q shortcuts)", 404, 16, COLOR_DIM_TEXT);

    /* The same "how to play" panel as on the start screen, as a reminder
     * before the next round. */
    DrawGuide(game, SCREEN_HEIGHT - GUIDE_HEIGHT - 16);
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
