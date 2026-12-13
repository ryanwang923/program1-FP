/*
 * audio.c - Real-time music stream and sound effects (see audio.h).
 *
 * The songs themselves (what notes play when, and how each instrument
 * sounds) are in songs.c. This file:
 *   - keeps the AudioStream filled with samples (GenerateMusic),
 *   - counts the music position in beats (the game's clock),
 *   - builds the short sound effects once at startup: one set per song,
 *     so the effects of every mode match its music.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: listening to the desktop and web builds, checking that
 * kicks line up with the on-screen beat pulse, and changing the BPM.
 */
#include "audio.h"
#include "config.h"
#include "songs.h"

#include <math.h>
#include <stdlib.h>

#define TWO_PI 6.28318530718f

/* ---------- Music ---------- */

/* Fills `frames` samples of the buffer and advances the beat position. */
static void GenerateMusic(Audio *a, short *out, int frames)
{
    double beatsPerSample = a->bpm / 60.0 / AUDIO_SAMPLE_RATE;
    for (int i = 0; i < frames; i++) {
        long s = (long)floor(a->beatPos * 4.0);     /* current 16th note */
        if (s != a->sixteenth) {
            a->sixteenth = s;
            SongTriggerSixteenth(a, s);
        }
        out[i] = (short)(SongSynthSample(a) * 32000.0f);
        a->beatPos += beatsPerSample;
    }
}

/* ---------- Sound effects ---------- */

typedef enum { WAVE_SINE, WAVE_SQUARE, WAVE_NOISE, WAVE_MARIMBA } WaveShape;

/* Adds one tone to `buf` (float samples) starting at `start` seconds.
 * The frequency slides from f0 to f1 and the volume fades out. */
static void AddTone(float *buf, int bufFrames, float start, float length,
                    float f0, float f1, float volume, WaveShape shape)
{
    int first = (int)(start * AUDIO_SAMPLE_RATE);
    int count = (int)(length * AUDIO_SAMPLE_RATE);
    float phase = 0.0f;
    unsigned int noiseState = 12345u;
    for (int i = 0; i < count && first + i < bufFrames; i++) {
        float t = (float)i / (float)count;          /* 0 -> 1 over the tone */
        float freq = f0 + (f1 - f0) * t;
        float env = (1.0f - t) * (1.0f - t);         /* quick fade out */
        phase += freq / AUDIO_SAMPLE_RATE;
        phase -= floorf(phase);
        float v;
        switch (shape) {
            case WAVE_SQUARE:  v = phase < 0.5f ? 1.0f : -1.0f; break;
            case WAVE_NOISE:   v = SynthNoise(&noiseState);     break;
            case WAVE_MARIMBA: v = SynthMarimba(phase);         break;
            default:           v = sinf(TWO_PI * phase);        break;
        }
        buf[first + i] += v * env * volume;
    }
}

/* Adds one note (MIDI number) of the given wave shape to `buf`. */
static void AddNote(float *buf, int bufFrames, float start, float length,
                    int midiNote, float volume, WaveShape shape)
{
    float f = SynthNoteToFreq(midiNote);
    AddTone(buf, bufFrames, start, length, f, f, volume, shape);
}

/* Infinite Version effects: marimba notes in B minor, the key of the
 * Infinite song, so they blend into the music.
 * Each Fill...Sfx function writes the effect into `mix` and returns its
 * length in seconds, or 0 when that effect uses the normal version. */
static float FillInfiniteSfx(float *mix, int frames, SfxId id)
{
    switch (id) {
        case SFX_EAT: {
            /* Wooden "chomp", a quick run up B minor, a soft shimmer. */
            AddNote(mix, frames, 0.0f, 0.08f, 71, 0.30f, WAVE_MARIMBA);    /* B4 */
            const int notes[3] = { 86, 90, 95 };                           /* D6 F#6 B6 */
            for (int i = 0; i < 3; i++)
                AddNote(mix, frames, 0.05f + i * 0.055f, 0.22f, notes[i], 0.26f, WAVE_MARIMBA);
            AddTone(mix, frames, 0.16f, 0.28f, 3951, 4186, 0.05f, WAVE_SINE);
            return 0.45f;
        }
        case SFX_BOOSTER: {
            const int notes[4] = { 71, 74, 78, 83 };                       /* B D F# B */
            for (int i = 0; i < 4; i++)
                AddNote(mix, frames, i * 0.06f, 0.16f, notes[i], 0.32f, WAVE_MARIMBA);
            return 0.36f;
        }
        case SFX_CRASH:
            AddTone(mix, frames, 0.0f, 0.45f, 0, 0, 0.45f, WAVE_NOISE);
            AddTone(mix, frames, 0.0f, 0.40f, 160, 40, 0.55f, WAVE_SINE);
            AddNote(mix, frames, 0.0f, 0.25f, 62, 0.30f, WAVE_MARIMBA);    /* D4 */
            AddNote(mix, frames, 0.12f, 0.35f, 59, 0.30f, WAVE_MARIMBA);   /* B3 */
            return 0.50f;
        case SFX_LIFE_LOST: {
            const int notes[3] = { 78, 74, 71 };                           /* F# D B, falling */
            for (int i = 0; i < 3; i++)
                AddNote(mix, frames, i * 0.08f, 0.18f, notes[i], 0.32f, WAVE_MARIMBA);
            return 0.40f;
        }
        case SFX_TAP_PERFECT:
            /* A clear marimba B4 with a small mallet click. */
            AddTone(mix, frames, 0.0f, 0.010f, 0, 0, 0.12f, WAVE_NOISE);
            AddNote(mix, frames, 0.0f, 0.09f, 71, 0.30f, WAVE_MARIMBA);
            return 0.09f;
        case SFX_TAP_GOOD:
            /* Softer and lower: marimba F#4. */
            AddTone(mix, frames, 0.0f, 0.008f, 0, 0, 0.07f, WAVE_NOISE);
            AddNote(mix, frames, 0.0f, 0.08f, 66, 0.22f, WAVE_MARIMBA);
            return 0.08f;
        case SFX_LEVEL_UP: {
            const int notes[4] = { 81, 85, 88, 93 };                       /* A C# E A */
            for (int i = 0; i < 4; i++)
                AddNote(mix, frames, i * 0.07f, 0.18f, notes[i], 0.28f, WAVE_MARIMBA);
            return 0.42f;
        }
        case SFX_MENU:
            AddNote(mix, frames, 0.0f, 0.06f, 83, 0.24f, WAVE_MARIMBA);    /* B5 */
            return 0.06f;
        default:
            return 0.0f;
    }
}

/* Hard Core effects: finger snaps and short square-wave "funk" stabs in
 * G minor, the key of the Hard Core song. */
static float FillHardcoreSfx(float *mix, int frames, SfxId id)
{
    switch (id) {
        case SFX_EAT: {
            /* Snap, then a quick bright run up G minor. */
            AddTone(mix, frames, 0.0f, 0.02f, 0, 0, 0.25f, WAVE_NOISE);
            const int notes[3] = { 79, 86, 91 };                           /* G5 D6 G6 */
            for (int i = 0; i < 3; i++)
                AddNote(mix, frames, 0.03f + i * 0.05f, 0.12f, notes[i], 0.16f, WAVE_SQUARE);
            AddTone(mix, frames, 0.14f, 0.26f, 3136, 3520, 0.06f, WAVE_SINE);
            return 0.42f;
        }
        case SFX_BOOSTER: {
            const int notes[4] = { 67, 70, 74, 79 };                       /* G Bb D G */
            for (int i = 0; i < 4; i++)
                AddNote(mix, frames, i * 0.055f, 0.09f, notes[i], 0.20f, WAVE_SQUARE);
            return 0.30f;
        }
        case SFX_CRASH:
            AddTone(mix, frames, 0.0f, 0.45f, 0, 0, 0.50f, WAVE_NOISE);
            AddTone(mix, frames, 0.0f, 0.40f, 160, 40, 0.55f, WAVE_SINE);
            AddTone(mix, frames, 0.0f, 0.35f, 196, 98, 0.16f, WAVE_SQUARE); /* G3 sliding down */
            return 0.50f;
        case SFX_LIFE_LOST: {
            const int notes[3] = { 74, 70, 67 };                           /* D Bb G, falling */
            for (int i = 0; i < 3; i++)
                AddNote(mix, frames, i * 0.08f, 0.12f, notes[i], 0.20f, WAVE_SQUARE);
            return 0.34f;
        }
        case SFX_TAP_PERFECT:
            /* Finger snap with a C5 "tock" underneath. */
            AddTone(mix, frames, 0.0f, 0.020f, 0, 0, 0.22f, WAVE_NOISE);
            AddTone(mix, frames, 0.0f, 0.07f, 540, 500, 0.20f, WAVE_SINE);
            return 0.07f;
        case SFX_TAP_GOOD:
            /* Softer snap, lower tone. */
            AddTone(mix, frames, 0.0f, 0.015f, 0, 0, 0.12f, WAVE_NOISE);
            AddTone(mix, frames, 0.0f, 0.06f, 370, 340, 0.16f, WAVE_SINE);
            return 0.06f;
        case SFX_LEVEL_UP: {
            const int notes[4] = { 74, 78, 81, 86 };                       /* D F# A D */
            for (int i = 0; i < 4; i++)
                AddNote(mix, frames, i * 0.07f, 0.11f, notes[i], 0.20f, WAVE_SQUARE);
            return 0.40f;
        }
        case SFX_MENU:
            AddNote(mix, frames, 0.0f, 0.05f, 79, 0.14f, WAVE_SQUARE);     /* G5 */
            return 0.05f;
        default:
            return 0.0f;
    }
}

/* Normal effects (also the fallback for the other sets). */
static float FillNormalSfx(float *mix, int frames, SfxId id)
{
    switch (id) {
        case SFX_EAT: {
            /* "Twinkle": a short "chomp" blip, then three quick high bell
             * notes going up, with a soft shimmer on top (the star sound). */
            AddTone(mix, frames, 0.0f, 0.06f, 440, 880, 0.22f, WAVE_SQUARE);
            const float notes[3] = { 1568, 2093, 2637 };    /* G6, C7, E7 */
            for (int i = 0; i < 3; i++)
                AddTone(mix, frames, 0.05f + i * 0.055f, 0.22f, notes[i], notes[i], 0.22f, WAVE_SINE);
            AddTone(mix, frames, 0.16f, 0.30f, 3136, 3520, 0.08f, WAVE_SINE);
            return 0.46f;
        }
        case SFX_BOOSTER: {
            const float notes[4] = { 523, 659, 784, 1046 };
            for (int i = 0; i < 4; i++)
                AddTone(mix, frames, i * 0.06f, 0.10f, notes[i], notes[i], 0.35f, WAVE_SINE);
            return 0.30f;
        }
        case SFX_CRASH:
            AddTone(mix, frames, 0.0f, 0.50f, 0, 0, 0.60f, WAVE_NOISE);
            AddTone(mix, frames, 0.0f, 0.40f, 160, 40, 0.60f, WAVE_SINE);
            return 0.50f;
        case SFX_LIFE_LOST:
            AddTone(mix, frames, 0.0f, 0.30f, 520, 180, 0.30f, WAVE_SQUARE);
            return 0.30f;
        case SFX_TAP_PERFECT:
            /* Like a low clave / tom tick: a click of noise and a short
             * mid tone (around C5) with a little body underneath. */
            AddTone(mix, frames, 0.0f, 0.012f, 0, 0, 0.14f, WAVE_NOISE);
            AddTone(mix, frames, 0.0f, 0.07f, 560, 500, 0.22f, WAVE_SINE);
            AddTone(mix, frames, 0.0f, 0.06f, 280, 250, 0.10f, WAVE_SINE);
            return 0.07f;
        case SFX_TAP_GOOD:
            /* Softer and lower, like a wooden knock. */
            AddTone(mix, frames, 0.0f, 0.008f, 0, 0, 0.08f, WAVE_NOISE);
            AddTone(mix, frames, 0.0f, 0.06f, 380, 330, 0.18f, WAVE_SINE);
            return 0.06f;
        case SFX_LEVEL_UP: {
            const float notes[4] = { 440, 554, 659, 880 };
            for (int i = 0; i < 4; i++)
                AddTone(mix, frames, i * 0.07f, 0.12f, notes[i], notes[i], 0.25f, WAVE_SQUARE);
            return 0.40f;
        }
        case SFX_WIN: {
            const float notes[5] = { 523, 659, 784, 1046, 1318 };
            for (int i = 0; i < 5; i++)
                AddTone(mix, frames, i * 0.09f, 0.30f, notes[i], notes[i], 0.30f, WAVE_SINE);
            return 0.80f;
        }
        case SFX_MENU:
        default:
            AddTone(mix, frames, 0.0f, 0.04f, 880, 880, 0.20f, WAVE_SINE);
            return 0.04f;
    }
}

/* Builds the samples of one effect of `song`'s set and turns them into a
 * raylib Sound. */
static Sound BuildSfx(SfxId id, SongId song)
{
    const float maxSeconds = 1.0f;
    int frames = (int)(maxSeconds * AUDIO_SAMPLE_RATE);
    float *mix = (float *)calloc((size_t)frames, sizeof(float));
    short *pcm = (short *)malloc((size_t)frames * sizeof(short));
    Sound sound = { 0 };
    if (mix == NULL || pcm == NULL) {
        free(mix);
        free(pcm);
        return sound;
    }

    float used = 0.0f;  /* length of the effect in seconds */
    if (song == SONG_INFINITE) used = FillInfiniteSfx(mix, frames, id);
    if (song == SONG_HARDCORE) used = FillHardcoreSfx(mix, frames, id);
    if (used <= 0.0f) used = FillNormalSfx(mix, frames, id);

    int usedFrames = (int)(used * AUDIO_SAMPLE_RATE);
    for (int i = 0; i < usedFrames; i++) {
        float v = mix[i];
        if (v > 1.0f) v = 1.0f;
        if (v < -1.0f) v = -1.0f;
        pcm[i] = (short)(v * 32000.0f);
    }

    Wave wave = { (unsigned int)usedFrames, AUDIO_SAMPLE_RATE, 16, 1, pcm };
    sound = LoadSoundFromWave(wave);    /* raylib copies the samples */
    free(mix);
    free(pcm);
    return sound;
}

/* ---------- Public functions ---------- */

void AudioInit(Audio *audio)
{
    InitAudioDevice();
    audio->ready = IsAudioDeviceReady();
    if (!audio->ready) {
        return;     /* no sound card: the game still works without sound */
    }

    audio->buffer = (short *)malloc(AUDIO_BUFFER_FRAMES * sizeof(short));
    if (audio->buffer == NULL) {
        CloseAudioDevice();
        audio->ready = false;
        return;
    }

    SetAudioStreamBufferSizeDefault(AUDIO_BUFFER_FRAMES);
    audio->stream = LoadAudioStream(AUDIO_SAMPLE_RATE, 16, 1);   /* 16-bit mono */

    SongSetSound(audio, SONG_NORMAL);
    audio->noiseState = 22222u;

    for (int s = 0; s < SONG_COUNT; s++) {
        for (int i = 0; i < SFX_COUNT; i++) {
            audio->sfx[s][i] = BuildSfx((SfxId)i, (SongId)s);
        }
    }
    audio->sfxLoaded = true;
}

void AudioClose(Audio *audio)
{
    if (!audio->ready) {
        return;
    }
    if (audio->sfxLoaded) {
        for (int s = 0; s < SONG_COUNT; s++) {
            for (int i = 0; i < SFX_COUNT; i++) UnloadSound(audio->sfx[s][i]);
        }
    }
    UnloadAudioStream(audio->stream);
    free(audio->buffer);
    audio->buffer = NULL;
    CloseAudioDevice();
    audio->ready = false;
}

void AudioMusicStart(Audio *audio, SongId song, float bpm)
{
    audio->song = song;
    SongSetSound(audio, song);
    audio->bpm = bpm;
    audio->beatPos = 0.0;
    audio->sixteenth = -1;
    audio->kick.env = audio->snare.env = audio->hat.env = 0.0f;
    audio->bass.env = audio->lead.env = 0.0f;
    for (int i = 0; i < 3; i++) audio->chord[i].env = 0.0f;
    audio->stallTimer = 0.0;
    audio->playing = true;
    audio->paused = false;
    if (!audio->ready) {
        return;
    }
    StopAudioStream(audio->stream);     /* drop anything left from the last round */
    PlayAudioStream(audio->stream);
    AudioUpdate(audio);                 /* fill the buffers right away */
}

void AudioMusicStop(Audio *audio)
{
    audio->playing = false;
    if (audio->ready) StopAudioStream(audio->stream);
}

void AudioMusicSetPaused(Audio *audio, bool paused)
{
    audio->paused = paused;
    if (!audio->ready || !audio->playing) return;
    if (paused) PauseAudioStream(audio->stream);
    else        ResumeAudioStream(audio->stream);
}

void AudioMusicSetBpm(Audio *audio, float bpm)
{
    audio->bpm = bpm;
}

void AudioUpdate(Audio *audio)
{
    if (!audio->ready || !audio->playing || audio->paused) {
        return;
    }
    bool wrote = false;
    /* A buffer is "processed" when raylib has finished playing it. */
    while (IsAudioStreamProcessed(audio->stream)) {
        GenerateMusic(audio, audio->buffer, AUDIO_BUFFER_FRAMES);
        UpdateAudioStream(audio->stream, audio->buffer, AUDIO_BUFFER_FRAMES);
        wrote = true;
    }
    /* If nothing is consumed for a while (e.g. the browser has not allowed
     * audio yet), the music clock is stuck: remember that. */
    audio->stallTimer = wrote ? 0.0 : audio->stallTimer + GetFrameTime();
}

double AudioMusicBeat(const Audio *audio)
{
    /* Between 1 and 2 buffers are always queued ahead of what is heard;
     * use the middle (1.5 buffers) as the estimate. */
    double queuedSeconds = 1.5 * AUDIO_BUFFER_FRAMES / (double)AUDIO_SAMPLE_RATE;
    return audio->beatPos - queuedSeconds * audio->bpm / 60.0;
}

bool AudioMusicClockOk(const Audio *audio)
{
    return audio->ready && audio->playing && audio->stallTimer < 0.5;
}

void AudioPlaySfx(Audio *audio, SfxId id)
{
    if (audio->ready && audio->sfxLoaded) {
        /* The effect set follows the song of the current / last round. */
        PlaySound(audio->sfx[audio->song][id]);
    }
}
