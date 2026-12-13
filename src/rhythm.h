/*
 * rhythm.h - The beat clock and the timing judgement of key presses.
 *
 * Beat clock: `beat` is the music position the player is hearing right
 * now, measured in beats (1.0 = one beat). It follows the synthesizer
 * (AudioMusicBeat) and is smoothed, because the synthesizer's estimate
 * only changes in buffer-sized jumps.
 *
 * Judgement: when a W/A/S/D key is pressed, its distance to the nearest
 * beat is converted to milliseconds:
 *     |error| <= PERFECT_WINDOW_MS  -> PERFECT
 *     |error| <= GOOD_WINDOW_MS     -> GOOD
 *     otherwise                     -> MISS (combo is reset)
 * Only the first press per beat is judged, so mashing keys does not help.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: unit tests in tests/test_logic.c (judgement windows,
 * one judgement per beat, combo multiplier) and by playing.
 */
#ifndef RHYTHM_H
#define RHYTHM_H

#include <stdbool.h>

typedef enum {
    JUDGE_NONE = 0,     /* not judged (this beat was already judged) */
    JUDGE_PERFECT,
    JUDGE_GOOD,
    JUDGE_MISS
} Judgement;

typedef struct {
    double beat;        /* beat the player is hearing now (smoothed) */
    float bpm;          /* current tempo */
    bool started;       /* false until the first sync with the music */
    float offsetMs;     /* player calibration: extra audio delay in ms */

    long lastJudgedBeat;/* beat number of the last judged key press */
    int combo;          /* PERFECT / GOOD presses in a row */
    int maxCombo;
    int perfects, goods, misses;
} Rhythm;

/* Starts a new round at beat 0. Keeps the player's calibration offset. */
void RhythmReset(Rhythm *r, float bpm);

/* Moves the clock forward by `dt` seconds and pulls it towards the
 * music position `audioBeat`. If the music clock is not usable
 * (audioOk == false), the clock simply runs on its own. */
void RhythmUpdateClock(Rhythm *r, double audioBeat, bool audioOk, float dt);

/* Judges a key press made right now and updates the combo. */
Judgement RhythmJudge(Rhythm *r);

/* Timing error in milliseconds of a press at beat position `beat`
 * (negative = early, positive = late). */
double RhythmErrorMs(double beat, float bpm);

/* Score multiplier from the current combo: 1, 2, 3 or 4. */
int RhythmMultiplier(const Rhythm *r);

/* 1.0 exactly on a beat, falling to 0.0 shortly after: for pulsing visuals. */
float RhythmPulse(const Rhythm *r);

#endif /* RHYTHM_H */
