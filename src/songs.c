/*
 * songs.c - The three songs of the synthesizer (see songs.h).
 *
 * How a song is played:
 *   - audio.c calls SongTriggerSixteenth() every time the music reaches a
 *     new 16th note. That function looks up the song's tables (local
 *     constant arrays, not globals) and starts notes: it sets a voice's
 *     frequency and puts its volume envelope back to 1.
 *   - SongSynthSample() is called for every sample. It turns each voice
 *     into a wave (sine, saw, square, marimba ...), lets its envelope
 *     decay, and mixes everything together.
 *   - A bar has 16 sixteenth notes: positions 0, 4, 8, 12 are the beats.
 *
 * MIDI note numbers are used for pitches: 60 = C4 (middle C), +1 = one
 * semitone higher, +12 = one octave higher.
 *
 * AI disclosure: songs composed and coded with Claude (Anthropic).
 * Checked by: listening to all three songs in the desktop and web builds
 * and checking that the kick stays on the on-screen beat at every tempo.
 */
#include "songs.h"
#include "config.h"

#include <math.h>

#define TWO_PI    6.28318530718f
#define SONG_BARS 8     /* every song loops over 8 bars ... */
#define CHORDS    4     /* ... which is its 4 chords played twice */

/* ---------- Helpers ---------- */

float SynthNoteToFreq(int midiNote)
{
    return 440.0f * powf(2.0f, (midiNote - 69) / 12.0f);
}

float SynthDecayFor(float seconds)
{
    return expf(-1.0f / (seconds * AUDIO_SAMPLE_RATE));
}

/* A linear congruential generator: cheap pseudo-random numbers. */
float SynthNoise(unsigned int *state)
{
    *state = *state * 1664525u + 1013904223u;
    return (float)((*state >> 16) & 0xFFFF) / 32768.0f - 1.0f;
}

/* Real marimba bars ring with a strong 4th harmonic (4x the frequency):
 * adding it to a sine gives the "wooden mallet" colour. */
float SynthMarimba(float phase)
{
    return sinf(TWO_PI * phase) * 0.8f + sinf(TWO_PI * 4.0f * phase) * 0.25f;
}

/* Starts a note on a voice at `volume` (0..1). */
static void Play(Voice *v, int midiNote, float volume)
{
    v->freq = SynthNoteToFreq(midiNote);
    v->env = volume;
}

/* Starts a 3-note chord on the three chord voices. */
static void PlayChord(Audio *a, const int notes[3], float volume)
{
    for (int i = 0; i < 3; i++) Play(&a->chord[i], notes[i], volume);
}

/* Starts a kick drum. Ghost kicks (between beats) are quieter and
 * start lower so they never sound like the main beat. */
static void Kick(Audio *a, float volume, float punch)
{
    a->kick.env = volume;
    a->kickPitch = punch;
}

/* Advances the oscillator by one sample and returns the new phase 0..1. */
static float StepPhase(Voice *v)
{
    v->phase += v->freq / AUDIO_SAMPLE_RATE;
    if (v->phase >= 1.0f) v->phase -= 1.0f;
    return v->phase;
}

/* A second oscillator on the same voice, slightly out of tune
 * (`detune` = 1.006 is 0.6% higher). Two saws that drift against each
 * other give the wide "supersaw" sound of EDM chords. */
static float StepPhase2(Voice *v, float detune)
{
    v->phase2 += v->freq * detune / AUDIO_SAMPLE_RATE;
    if (v->phase2 >= 1.0f) v->phase2 -= 1.0f;
    return v->phase2;
}

static float Saw(float phase)    { return 2.0f * phase - 1.0f; }
static float Square(float phase) { return phase < 0.5f ? 1.0f : -1.0f; }

/* ---------- SONG_NORMAL: melodic progressive house ----------
 * Four-on-the-floor kick, claps on 2 and 4, open hi-hat and bass on every
 * off-beat, wide supersaw chords that "pump" (duck after every kick and
 * swell back, see PumpGain), and a plucked lead melody. */
static void NormalSongStep(Audio *a, int bar, int pos)
{
    const int roots[CHORDS] = { 42, 38, 45, 40 };          /* F#2 D2 A2 E2 */
    const int chords[CHORDS][3] = {
        { 57, 61, 66 },     /* F#m: A C# F# */
        { 57, 62, 66 },     /* D:   A D  F# */
        { 57, 61, 64 },     /* A:   A C# E  */
        { 56, 59, 64 },     /* E:   G# B E  */
    };
    /* Lead melody, one note per 8th note (-1 = rest, the note rings on). */
    const int melody[SONG_BARS][8] = {
        { 73, -1, 76, 78, -1, 76, 73, 71 },
        { 69, -1, -1, 71, 73, -1, 69, -1 },
        { 76, -1, 73, -1, 76, 78, 81, -1 },
        { 80, -1, 78, 76, -1, -1, 71, 73 },
        { 78, -1, 81, 78, -1, 76, 73, -1 },
        { 74, -1, 78, 81, -1, 78, 74, 73 },
        { 76, -1, 81, -1, 85, -1, 83, 81 },
        { 80, -1, -1, 76, -1, 78, -1, -1 },
    };
    int c = bar % CHORDS;

    if (pos == 0 || pos == 8) PlayChord(a, chords[c], 1.0f);
    if (pos == 4 || pos == 12) a->snare.env = 1.0f;                 /* clap */
    if (pos % 4 == 2) {                                             /* off-beat */
        a->hat.env = 1.0f;
        Play(&a->bass, roots[c], 1.0f);
    } else if (pos % 2 == 1) {
        a->hat.env = 0.25f;                                         /* soft 16ths */
    }
    if (pos % 2 == 0 && melody[bar][pos / 2] >= 0) {
        Play(&a->lead, melody[bar][pos / 2], 1.0f);
    }
}

/* ---------- SONG_INFINITE: tropical / dancehall pop ----------
 * The bounce comes from the "3-3-2" rhythm: the 16 sixteenths of a bar
 * are grouped 3 + 3 + 2 | 3 + 3 + 2, so the accents fall on positions
 * 0, 3, 6 | 8, 11, 14. The marimba riff AND the bass both play exactly
 * those accents, and quiet ghost kicks on 6 and 14 push them further. */
static void InfiniteSongStep(Audio *a, int bar, int pos)
{
    const int roots[CHORDS] = { 47, 40, 43, 45 };          /* B2 E2 G2 A2 */
    const int stabs[CHORDS][3] = {
        { 59, 62, 66 },     /* Bm: B D F# */
        { 59, 64, 67 },     /* Em: B E G  */
        { 59, 62, 67 },     /* G:  B D G  */
        { 57, 61, 64 },     /* A:  A C# E */
    };
    const int groove[6] = { 0, 3, 6, 8, 11, 14 };
    const int marimba[SONG_BARS][6] = {
        { 71, 74, 78, 76, 74, 71 },
        { 71, 76, 79, 78, 76, 71 },
        { 74, 71, 67, 71, 74, 79 },
        { 76, 73, 69, 73, 76, 81 },
        { 83, 81, 78, 74, 78, 81 },
        { 83, 79, 76, 79, 83, 86 },
        { 79, 78, 74, 71, 74, 79 },
        { 76, 73, 76, 81, -1, -1 },     /* a breath before the loop */
    };
    int c = bar % CHORDS;

    if (pos == 6 || pos == 14) Kick(a, 0.5f, 0.6f);                /* ghost kicks */
    if (pos == 4 || pos == 12) {                                    /* clap + chord */
        a->snare.env = 1.0f;
        PlayChord(a, stabs[c], 0.7f);
    }
    a->hat.env = (pos % 4 == 2) ? 0.9f : 0.35f;                     /* shaker */
    for (int i = 0; i < 6; i++) {
        if (groove[i] != pos) continue;
        /* The bass jumps an octave on the last note of each 3-3-2 group. */
        Play(&a->bass, roots[c] + ((i == 2 || i == 5) ? 12 : 0), 1.0f);
        if (marimba[bar][i] >= 0) Play(&a->lead, marimba[bar][i], 1.0f);
    }
}

/* ---------- SONG_HARDCORE: sassy pop / R&B ----------
 * Finger snaps on 2 and 4, a bouncy staccato bass with octave jumps,
 * a short staccato synth riff (like a chanted vocal line), organ chord
 * stabs between the beats and a hi-hat roll at the end of every bar. */
static void HardcoreSongStep(Audio *a, int bar, int pos)
{
    const int roots[CHORDS] = { 43, 39, 36, 38 };          /* G2 Eb2 C2 D2 */
    const int stabs[CHORDS][3] = {
        { 55, 58, 62 },     /* Gm: G  Bb D  */
        { 55, 58, 63 },     /* Eb: G  Bb Eb */
        { 55, 60, 63 },     /* Cm: G  C  Eb */
        { 54, 57, 62 },     /* D:  F# A  D  */
    };
    const int bassHits[7] = { 0, 3, 6, 7, 10, 12, 14 };
    const int bassJump[7] = { 0, 12, 0, 0, 7, 0, 12 };      /* semitones above the root */
    const int riffHits[8] = { 0, 2, 3, 6, 8, 10, 11, 14 };
    const int riff[SONG_BARS][8] = {
        { 67, 67, 70, 67, 74, 72, 70, 67 },
        { 70, 70, 67, 63, 70, 72, 70, 67 },
        { 72, 72, 75, 72, 70, 72, 74, 75 },
        { 74, 74, 78, 74, 72, 69, 66, 69 },
        { 79, 77, 74, 77, 79, -1, 82, 79 },
        { 75, 74, 70, 74, 75, -1, 79, 75 },
        { 72, 75, 79, 75, 72, -1, 70, 72 },
        { 74, 78, 81, 78, 74, -1, -1, -1 },     /* stop-time before the loop */
    };
    int c = bar % CHORDS;

    if (pos == 4 || pos == 12) {                                    /* finger snap */
        a->snare.freq = 1800.0f;
        a->snare.env = 1.0f;
    }
    if (pos % 2 == 0 || pos == 13 || pos == 15) {                   /* hats + roll */
        a->hat.env = (pos % 4 == 2 || pos >= 13) ? 0.8f : 0.4f;
    }
    if (pos == 2 || pos == 10) PlayChord(a, stabs[c], 0.6f);         /* organ stabs */
    for (int i = 0; i < 7; i++) {
        if (bassHits[i] == pos) Play(&a->bass, roots[c] + bassJump[i], 1.0f);
    }
    for (int i = 0; i < 8; i++) {
        if (riffHits[i] == pos && riff[bar][i] >= 0) Play(&a->lead, riff[bar][i], 1.0f);
    }
}

/* ---------- Public functions ---------- */

void SongSetSound(Audio *a, SongId song)
{
    /* Decay times in seconds:  kick  punch  snare  hat    bass   lead   chord */
    const float decays[SONG_COUNT][7] = {
        /* NORMAL   */        { 0.12f, 0.03f, 0.09f, 0.05f, 0.12f, 0.14f, 1.20f },
        /* INFINITE */        { 0.14f, 0.025f,0.06f, 0.025f,0.12f, 0.20f, 0.15f },
        /* HARDCORE */        { 0.11f, 0.02f, 0.035f,0.02f, 0.09f, 0.06f, 0.10f },
    };
    const float *d = decays[song];
    a->kick.decay     = SynthDecayFor(d[0]);
    a->kickPitchDecay = SynthDecayFor(d[1]);
    a->snare.decay    = SynthDecayFor(d[2]);
    a->hat.decay      = SynthDecayFor(d[3]);
    a->bass.decay     = SynthDecayFor(d[4]);
    a->lead.decay     = SynthDecayFor(d[5]);
    for (int i = 0; i < 3; i++) a->chord[i].decay = SynthDecayFor(d[6]);
}

void SongTriggerSixteenth(Audio *a, long s)
{
    /* Count-in bar: a click on each of the 4 beats, higher on the last one. */
    if (s < COUNT_IN_BEATS * 4) {
        if (s % 4 == 0) {
            Play(&a->lead, s == (COUNT_IN_BEATS - 1) * 4 ? 93 : 81, 1.0f);
            a->hat.env = 1.0f;
        }
        return;
    }

    long step = (s - COUNT_IN_BEATS * 4) % (SONG_BARS * 16);
    int bar = (int)(step / 16);     /* bar of the loop, 0..7 */
    int pos = (int)(step % 16);     /* 16th note inside the bar */

    if (pos % 4 == 0) Kick(a, 1.0f, 1.0f);   /* every song: kick on every beat */

    switch (a->song) {
        case SONG_INFINITE: InfiniteSongStep(a, bar, pos); break;
        case SONG_HARDCORE: HardcoreSongStep(a, bar, pos); break;
        default:            NormalSongStep(a, bar, pos);   break;
    }
}

/* Side-chain "pump" of EDM: right after each kick the chords drop to 20%
 * and swell back to full volume by the middle of the beat (smoothstep).
 * The beat position comes from the music clock itself. */
static float PumpGain(const Audio *a)
{
    float frac = (float)(a->beatPos - floor(a->beatPos));   /* 0..1 inside a beat */
    if (frac >= 0.45f) return 1.0f;
    float k = frac / 0.45f;
    return 0.2f + 0.8f * k * k * (3.0f - 2.0f * k);
}

float SongSynthSample(Audio *a)
{
    /* Kick: a sine wave whose pitch drops quickly -> "boom". */
    a->kick.freq = 48.0f + 110.0f * a->kickPitch;
    a->kickPitch *= a->kickPitchDecay;
    float kick = sinf(TWO_PI * StepPhase(&a->kick)) * a->kick.env;

    float noise = SynthNoise(&a->noiseState);
    float hat = noise * a->hat.env;     /* hi-hat / shaker: a short noise burst */

    float snare, bass, lead, chord = 0.0f, mix;
    switch (a->song) {
        case SONG_INFINITE: {
            snare = noise * a->snare.env;                               /* clap */
            float p = StepPhase(&a->bass);                              /* sub + octave */
            bass = (sinf(TWO_PI * p) + 0.35f * sinf(TWO_PI * 2.0f * p)) * a->bass.env;
            lead = SynthMarimba(StepPhase(&a->lead)) * a->lead.env;
            for (int i = 0; i < 3; i++)
                chord += SynthMarimba(StepPhase(&a->chord[i])) * a->chord[i].env;
            mix = kick * 0.90f + snare * 0.32f + hat * 0.08f + bass * 0.38f
                + lead * 0.28f + chord * 0.08f;
            break;
        }
        case SONG_HARDCORE: {
            /* Finger snap: a noise click plus a short high tone. */
            snare = (noise * 0.6f + sinf(TWO_PI * StepPhase(&a->snare)) * 0.4f) * a->snare.env;
            bass = Square(StepPhase(&a->bass)) * a->bass.env;
            lead = Square(StepPhase(&a->lead)) * a->lead.env;
            for (int i = 0; i < 3; i++) {                               /* organ */
                float p = StepPhase(&a->chord[i]);
                chord += (sinf(TWO_PI * p) + 0.5f * sinf(TWO_PI * 2.0f * p)) * a->chord[i].env;
            }
            mix = kick * 0.90f + snare * 0.32f + hat * 0.10f + bass * 0.24f
                + lead * 0.12f + chord * 0.10f;
            break;
        }
        default: {
            snare = noise * a->snare.env;                               /* clap */
            bass = Saw(StepPhase(&a->bass)) * a->bass.env;
            lead = Square(StepPhase(&a->lead)) * a->lead.env;           /* pluck */
            for (int i = 0; i < 3; i++) {                               /* supersaw */
                Voice *v = &a->chord[i];
                chord += (Saw(StepPhase(v)) + Saw(StepPhase2(v, 1.006f))) * 0.5f * v->env;
            }
            chord *= PumpGain(a);
            mix = kick * 0.95f + snare * 0.30f + hat * 0.08f + bass * 0.30f
                + lead * 0.14f + chord * 0.09f;
            break;
        }
    }

    /* Every envelope fades a little each sample. */
    a->kick.env  *= a->kick.decay;
    a->snare.env *= a->snare.decay;
    a->hat.env   *= a->hat.decay;
    a->bass.env  *= a->bass.decay;
    a->lead.env  *= a->lead.decay;
    for (int i = 0; i < 3; i++) a->chord[i].env *= a->chord[i].decay;

    mix *= MUSIC_VOLUME;
    if (mix > 1.0f) mix = 1.0f;
    if (mix < -1.0f) mix = -1.0f;
    return mix;
}
