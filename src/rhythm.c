/*
 * rhythm.c - Beat clock and timing judgement (see rhythm.h).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: unit tests in tests/test_logic.c (judgement windows,
 * one judgement per beat, combo multiplier) and by playing.
 */
#include "rhythm.h"
#include "config.h"

#include <math.h>

/* If the smoothed clock is further than this from the music, jump. */
#define CLOCK_SNAP_BEATS   0.25
/* How strongly the clock is pulled towards the music each frame (0..1). */
#define CLOCK_PULL         0.1

void RhythmReset(Rhythm *r, float bpm)
{
    r->beat = 0.0;
    r->bpm = bpm;
    r->started = false;
    r->lastJudgedBeat = -1000;
    r->combo = 0;
    r->maxCombo = 0;
    r->perfects = r->goods = r->misses = 0;
}

void RhythmUpdateClock(Rhythm *r, double audioBeat, bool audioOk, float dt)
{
    if (dt > 0.1f) dt = 0.1f;       /* ignore huge frame times (hidden tab) */
    double beatsPerSecond = r->bpm / 60.0;

    if (!audioOk) {
        r->beat += dt * beatsPerSecond;     /* no music: run on a timer */
        return;
    }

    /* What the player hears, shifted by their calibration offset. */
    double target = audioBeat - (r->offsetMs / 1000.0) * beatsPerSecond;

    if (!r->started || fabs(target - r->beat) > CLOCK_SNAP_BEATS) {
        r->beat = target;
        r->started = true;
    } else {
        r->beat += dt * beatsPerSecond;         /* advance smoothly ... */
        r->beat += (target - r->beat) * CLOCK_PULL;   /* ... and stay in sync */
    }
}

double RhythmErrorMs(double beat, float bpm)
{
    double nearest = floor(beat + 0.5);     /* round to the closest beat */
    return (beat - nearest) * 60000.0 / bpm;
}

Judgement RhythmJudge(Rhythm *r)
{
    long nearest = (long)floor(r->beat + 0.5);
    if (nearest == r->lastJudgedBeat) {
        return JUDGE_NONE;          /* this beat already has a judgement */
    }
    r->lastJudgedBeat = nearest;

    double error = fabs(RhythmErrorMs(r->beat, r->bpm));
    if (error <= PERFECT_WINDOW_MS) {
        r->perfects++;
        r->combo++;
    } else if (error <= GOOD_WINDOW_MS) {
        r->goods++;
        r->combo++;
    } else {
        r->misses++;
        r->combo = 0;
        return JUDGE_MISS;
    }
    if (r->combo > r->maxCombo) r->maxCombo = r->combo;
    return (error <= PERFECT_WINDOW_MS) ? JUDGE_PERFECT : JUDGE_GOOD;
}

int RhythmMultiplier(const Rhythm *r)
{
    if (r->combo >= COMBO_FOR_X4) return 4;
    if (r->combo >= COMBO_FOR_X3) return 3;
    if (r->combo >= COMBO_FOR_X2) return 2;
    return 1;
}

float RhythmPulse(const Rhythm *r)
{
    double frac = r->beat - floor(r->beat);     /* 0..1 inside the beat */
    float pulse = 1.0f - (float)frac * 4.0f;    /* fades out in a quarter beat */
    return pulse > 0.0f ? pulse : 0.0f;
}
