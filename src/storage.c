/*
 * storage.c - High score persistence (see storage.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: setting a high score, restarting the program / reloading
 * the page, and checking that the score is still shown.
 */
#include "storage.h"

#include <stdio.h>

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>

/* EM_JS defines a small JavaScript function that C code can call.
 * try / catch: some browsers block localStorage inside an iframe
 * (e.g. on itch.io with strict privacy settings); then nothing is saved. */
EM_JS(int, JsLoadHighScore, (void), {
    try { return Number(localStorage.getItem("rhythmSnakeHighScore")) || 0; }
    catch (e) { return 0; }
});
EM_JS(void, JsSaveHighScore, (int score), {
    try { localStorage.setItem("rhythmSnakeHighScore", String(score)); }
    catch (e) { }
});

int StorageLoadHighScore(void)
{
    return JsLoadHighScore();
}

void StorageSaveHighScore(int score)
{
    JsSaveHighScore(score);
}

#else

#define HIGH_SCORE_FILE "highscore.txt"

int StorageLoadHighScore(void)
{
    int score = 0;
    FILE *file = fopen(HIGH_SCORE_FILE, "r");
    if (file != NULL) {
        if (fscanf(file, "%d", &score) != 1) {
            score = 0;      /* empty or damaged file */
        }
        fclose(file);
    }
    return score;
}

void StorageSaveHighScore(int score)
{
    FILE *file = fopen(HIGH_SCORE_FILE, "w");
    if (file != NULL) {
        fprintf(file, "%d\n", score);
        fclose(file);
    }
}

#endif
