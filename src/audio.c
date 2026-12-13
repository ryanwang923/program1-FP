/*
 * audio.c - Real-time music synthesizer and sound effects (see audio.h).
 *
 * The song: an 8-bar count-in-plus-loop in A minor.
 *   bar 0         count-in: a click on every beat ("1, 2, 3, 4")
 *   bars 1, 2, ...  4-bar loop over the chords Am - F - C - G with
 *                 kick on every beat, snare on beats 2 and 4, hi-hats on
 *                 every 8th note, a syncopated bass and an arpeggio.
 * The kick drum always lands exactly on the beat, so it is the sound
 * the player should tap along with.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: listening to the desktop and web builds, checking that
 * kicks line up with the on-screen beat pulse, and changing the BPM.
 */
#include "audio.h"
#include "config.h"

#include <math.h>
#include <stdlib.h>

#define TWO_PI 6.28318530718f

#define CHORD_COUNT 4   /* the loop is 4 bars, one chord per bar */


static float NoteToFreq(int midiNote)
{
    return 440.0f * powf(2.0f, (midiNote - 69) / 12.0f);
}

/* Envelope multiplier so that loudness falls to ~37% after `seconds`. */
static float DecayFor(float seconds)
{
    return expf(-1.0f / (seconds * AUDIO_SAMPLE_RATE));
}

/* Simple pseudo-random noise in [-1, 1] (a linear congruential generator).
 * Its state lives in the Audio struct, so no global variable is needed. */
static float NextNoise(unsigned int *state)
{
    *state = *state * 1664525u + 1013904223u;
    return (float)((*state >> 16) & 0xFFFF) / 32768.0f - 1.0f;
}

static void TriggerNote(Voice *v, float freq)
{
    v->freq = freq;
    v->env = 1.0f;
}

/* Advances the oscillator by one sample and returns the new phase. */
static float StepPhase(Voice *v)
{
    v->phase += v->freq / AUDIO_SAMPLE_RATE;
    if (v->phase >= 1.0f) v->phase -= 1.0f;
    return v->phase;
}

/* ---------- Music ---------- */

/* Called whenever the music reaches a new 16th note.
 * The song data are local constant tables (not global variables). */
static void TriggerSixteenth(Audio *a, long s)
{
    /* MIDI note numbers. 69 = A4 = 440 Hz; +12 = one octave higher. */
    const int chordRoots[CHORD_COUNT] = { 45, 41, 48, 43 };      /* A2 F2 C3 G2 */
    const int chordTones[CHORD_COUNT][4] = {
        { 69, 72, 76, 81 },     /* A minor: A C E A */
        { 65, 69, 72, 77 },     /* F major: F A C F */
        { 67, 72, 76, 79 },     /* C major: G C E G */
        { 67, 71, 74, 79 },     /* G major: G B D G */
    };
    /* 16th-note positions (0..15 in a bar) where the bass plays. */
    const bool bassPattern[16] = { 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0 };

    /* Count-in bar: a click on each of the 4 beats, higher on the last one. */
    if (s < COUNT_IN_BEATS * 4) {
        if (s % 4 == 0) {
            TriggerNote(&a->lead, NoteToFreq(s == (COUNT_IN_BEATS - 1) * 4 ? 93 : 81));
            a->hat.env = 1.0f;
        }
        return;
    }

    long step = (s - COUNT_IN_BEATS * 4) % (CHORD_COUNT * 16);
    int bar = (int)(step / 16);     /* which chord */
    int pos = (int)(step % 16);     /* 16th note inside the bar */

    if (pos % 4 == 0) {             /* every beat */
        a->kick.env = 1.0f;
        a->kickPitch = 1.0f;
    }
    if (pos == 4 || pos == 12) {    /* beats 2 and 4 */
        TriggerNote(&a->snare, 190.0f);
    }
    if (pos % 2 == 0) {             /* every 8th note */
        a->hat.env = (pos % 4 == 2) ? 1.0f : 0.5f;   /* off-beats louder */
    }
    if (bassPattern[pos]) {
        int octaveUp = (pos == 6 || pos == 14) ? 12 : 0;
        TriggerNote(&a->bass, NoteToFreq(chordRoots[bar] + octaveUp));
    }
    if (pos % 2 == 0) {             /* arpeggio: up through the chord tones */
        int tone = chordTones[bar][(pos / 2) % 4];
        TriggerNote(&a->lead, NoteToFreq(tone));
    }
}

/* Computes one sample of the mix, in the range [-1, 1]. */
static float SynthSample(Audio *a)
{
    /* Kick: a sine wave whose pitch drops quickly -> "boom". */
    a->kick.freq = 48.0f + 110.0f * a->kickPitch;
    a->kickPitch *= a->kickPitchDecay;
    float kick = sinf(TWO_PI * StepPhase(&a->kick)) * a->kick.env;
    a->kick.env *= a->kick.decay;

    /* Snare: noise plus a short tone. */
    float noise = NextNoise(&a->noiseState);
    float snare = (noise * 0.7f + sinf(TWO_PI * StepPhase(&a->snare)) * 0.3f) * a->snare.env;
    a->snare.env *= a->snare.decay;

    /* Hi-hat: very short noise burst. */
    float hat = noise * a->hat.env;
    a->hat.env *= a->hat.decay;

    /* Bass: triangle wave. */
    float p = StepPhase(&a->bass);
    float bass = (4.0f * fabsf(p - 0.5f) - 1.0f) * a->bass.env;
    a->bass.env *= a->bass.decay;

    /* Lead: soft square wave (two-level pulse). */
    float lead = (StepPhase(&a->lead) < 0.5f ? 1.0f : -1.0f) * a->lead.env;
    a->lead.env *= a->lead.decay;

    float mix = kick * 0.90f + snare * 0.35f + hat * 0.12f + bass * 0.45f + lead * 0.10f;
    mix *= MUSIC_VOLUME;
    if (mix > 1.0f) mix = 1.0f;
    if (mix < -1.0f) mix = -1.0f;
    return mix;
}

/* Fills `frames` samples of the buffer and advances the beat position. */
static void GenerateMusic(Audio *a, short *out, int frames)
{
    double beatsPerSample = a->bpm / 60.0 / AUDIO_SAMPLE_RATE;
    for (int i = 0; i < frames; i++) {
        long s = (long)floor(a->beatPos * 4.0);     /* current 16th note */
        if (s != a->sixteenth) {
            a->sixteenth = s;
            TriggerSixteenth(a, s);
        }
        out[i] = (short)(SynthSample(a) * 32000.0f);
        a->beatPos += beatsPerSample;
    }
}

/* ---------- Sound effects ---------- */

typedef enum { WAVE_SINE, WAVE_SQUARE, WAVE_NOISE } WaveShape;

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
            case WAVE_SQUARE: v = phase < 0.5f ? 1.0f : -1.0f;  break;
            case WAVE_NOISE:  v = NextNoise(&noiseState);        break;
            default:          v = sinf(TWO_PI * phase);           break;
        }
        buf[first + i] += v * env * volume;
    }
}

/* Builds the samples of one effect and turns them into a raylib Sound. */
static Sound BuildSfx(SfxId id)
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
    switch (id) {
        case SFX_EAT: {
            /* "Twinkle": a short "chomp" blip, then three quick high bell
             * notes going up, with a soft shimmer on top (the star sound). */
            AddTone(mix, frames, 0.0f, 0.06f, 440, 880, 0.22f, WAVE_SQUARE);
            const float notes[3] = { 1568, 2093, 2637 };    /* G6, C7, E7 */
            for (int i = 0; i < 3; i++)
                AddTone(mix, frames, 0.05f + i * 0.055f, 0.22f, notes[i], notes[i], 0.22f, WAVE_SINE);
            AddTone(mix, frames, 0.16f, 0.30f, 3136, 3520, 0.08f, WAVE_SINE);
            used = 0.46f;
            break;
        }
        case SFX_BOOSTER: {
            const float notes[4] = { 523, 659, 784, 1046 };
            for (int i = 0; i < 4; i++)
                AddTone(mix, frames, i * 0.06f, 0.10f, notes[i], notes[i], 0.35f, WAVE_SINE);
            used = 0.30f;
            break;
        }
        case SFX_CRASH:
            AddTone(mix, frames, 0.0f, 0.50f, 0, 0, 0.60f, WAVE_NOISE);
            AddTone(mix, frames, 0.0f, 0.40f, 160, 40, 0.60f, WAVE_SINE);
            used = 0.50f;
            break;
        case SFX_LIFE_LOST:
            AddTone(mix, frames, 0.0f, 0.30f, 520, 180, 0.30f, WAVE_SQUARE);
            used = 0.30f;
            break;
        case SFX_TAP_PERFECT:
            /* Like a rim-shot / clave: a click of noise and a short high tone. */
            AddTone(mix, frames, 0.0f, 0.015f, 0, 0, 0.18f, WAVE_NOISE);
            AddTone(mix, frames, 0.0f, 0.05f, 2400, 2200, 0.16f, WAVE_SINE);
            used = 0.05f;
            break;
        case SFX_TAP_GOOD:
            /* Softer and lower, like a wood block. */
            AddTone(mix, frames, 0.0f, 0.01f, 0, 0, 0.10f, WAVE_NOISE);
            AddTone(mix, frames, 0.0f, 0.045f, 1300, 1150, 0.12f, WAVE_SINE);
            used = 0.045f;
            break;
        case SFX_LEVEL_UP: {
            const float notes[4] = { 440, 554, 659, 880 };
            for (int i = 0; i < 4; i++)
                AddTone(mix, frames, i * 0.07f, 0.12f, notes[i], notes[i], 0.25f, WAVE_SQUARE);
            used = 0.40f;
            break;
        }
        case SFX_WIN: {
            const float notes[5] = { 523, 659, 784, 1046, 1318 };
            for (int i = 0; i < 5; i++)
                AddTone(mix, frames, i * 0.09f, 0.30f, notes[i], notes[i], 0.30f, WAVE_SINE);
            used = 0.80f;
            break;
        }
        case SFX_MENU:
        default:
            AddTone(mix, frames, 0.0f, 0.04f, 880, 880, 0.20f, WAVE_SINE);
            used = 0.04f;
            break;
    }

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

    audio->kick.decay  = DecayFor(0.12f);
    audio->kickPitchDecay = DecayFor(0.03f);
    audio->snare.decay = DecayFor(0.07f);
    audio->hat.decay   = DecayFor(0.02f);
    audio->bass.decay  = DecayFor(0.22f);
    audio->lead.decay  = DecayFor(0.10f);
    audio->noiseState  = 22222u;

    for (int i = 0; i < SFX_COUNT; i++) {
        audio->sfx[i] = BuildSfx((SfxId)i);
    }
    audio->sfxLoaded = true;
}

void AudioClose(Audio *audio)
{
    if (!audio->ready) {
        return;
    }
    if (audio->sfxLoaded) {
        for (int i = 0; i < SFX_COUNT; i++) UnloadSound(audio->sfx[i]);
    }
    UnloadAudioStream(audio->stream);
    free(audio->buffer);
    audio->buffer = NULL;
    CloseAudioDevice();
    audio->ready = false;
}

void AudioMusicStart(Audio *audio, float bpm)
{
    audio->bpm = bpm;
    audio->beatPos = 0.0;
    audio->sixteenth = -1;
    audio->kick.env = audio->snare.env = audio->hat.env = 0.0f;
    audio->bass.env = audio->lead.env = 0.0f;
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
        PlaySound(audio->sfx[id]);
    }
}
