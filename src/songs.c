/*
 * songs.c - The three songs of the synthesizer (see songs.h).
 *
 * How a song is played:
 *   - audio.c calls SongTriggerSixteenth() every time the music reaches a
 *     new 16th note. That function looks up the song's tables (local
 *     constant arrays, not globals) and starts notes: it sets a voice's
 *     frequency and puts its volume envelope back up.
 *   - SongSynthSample() is called for every sample. It turns each voice
 *     into a wave (sine, saw, square ...), lets its envelope decay, and
 *     mixes everything together.
 *   - A bar has 16 sixteenth notes: positions 0, 4, 8, 12 are the beats.
 *
 * MIDI note numbers are used for pitches: 60 = C4 (middle C), +1 = one
 * semitone higher, +12 = one octave higher.
 *
 * AI disclosure: songs composed and coded with Claude (Anthropic).
 * Checked by: listening to all three songs in the desktop and web builds,
 * rendering them offline to check the volume, and checking that the kick
 * stays on the on-screen beat at every tempo.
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

/* Starts a kick drum. `punch` is how high its pitch starts: bigger =
 * harder attack. Extra kicks between the beats are quieter, so the beat
 * itself always stays the loudest. */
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
 * (`detune` = 1.006 is 0.6% higher). Two saws drifting against each
 * other sound much bigger and wider than one. */
static float StepPhase2(Voice *v, float detune)
{
    v->phase2 += v->freq * detune / AUDIO_SAMPLE_RATE;
    if (v->phase2 >= 1.0f) v->phase2 -= 1.0f;
    return v->phase2;
}

static float Sine(float phase)     { return sinf(TWO_PI * phase); }
static float Saw(float phase)      { return 2.0f * phase - 1.0f; }
static float Triangle(float phase) { return 4.0f * fabsf(phase - 0.5f) - 1.0f; }
static float Square(float phase)   { return phase < 0.5f ? 1.0f : -1.0f; }

/* Distortion: pushes the wave into a soft limit, which adds the gritty
 * overtones of an overdriven amplifier. x / (1 + |x|) never exceeds 1. */
static float Drive(float x, float gain)
{
    x *= gain;
    return x / (1.0f + fabsf(x));
}

/* ---------- SONG_NORMAL: relaxing lo-fi ----------
 * Soft "lo-fi hip-hop" style in C major: jazzy 7th chords on a warm
 * electric piano, a round sine bass, a quiet rim click on 2 and 4, a
 * gentle music-box melody with lots of space, and faint vinyl crackle.
 * The kick is soft but still on every beat. */
static void NormalSongStep(Audio *a, int bar, int pos)
{
    const int roots[CHORDS] = { 41, 40, 38, 36 };          /* F2 E2 D2 C2 */
    const int chords[CHORDS][3] = {
        { 57, 60, 64 },     /* Fmaj7: A C E (the F is in the bass) */
        { 55, 59, 62 },     /* Em7:   G B D */
        { 53, 57, 60 },     /* Dm7:   F A C */
        { 55, 59, 64 },     /* Cmaj7: G B E */
    };
    /* Melody, one note per 8th note (-1 = rest, the last note rings on). */
    const int melody[SONG_BARS][8] = {
        { 76, -1, -1, 79, -1, -1, 81, -1 },
        { 79, -1, -1, -1, 76, -1, 74, -1 },
        { 74, -1, 77, -1, 81, -1, -1, 79 },
        { 76, -1, -1, -1, -1, -1, -1, -1 },
        { 81, -1, -1, 84, -1, 83, 81, -1 },
        { 79, -1, -1, -1, 76, -1, 79, -1 },
        { 77, -1, 76, -1, 74, -1, 72, -1 },
        { 71, -1, -1, 72, -1, -1, -1, -1 },
    };
    int c = bar % CHORDS;

    /* Lazy piano: on the beat, then pushed late and soft. */
    if (pos == 0)  PlayChord(a, chords[c], 1.0f);
    if (pos == 6)  PlayChord(a, chords[c], 0.55f);
    if (pos == 11) PlayChord(a, chords[c], 0.4f);
    if (pos == 4 || pos == 12) {                                    /* rim click */
        a->snare.freq = 320.0f;
        a->snare.env = 0.8f;
    }
    if (pos % 2 == 0) a->hat.env = (pos % 4 == 2) ? 0.6f : 0.25f;
    if (pos == 0 || pos == 7) Play(&a->bass, roots[c], 1.0f);
    if (pos == 10)            Play(&a->bass, roots[c] + 7, 0.7f);  /* the fifth */
    if (pos % 2 == 0 && melody[bar][pos / 2] >= 0) {
        Play(&a->lead, melody[bar][pos / 2], 1.0f);
    }
}

/* ---------- SONG_INFINITE: catchy pop with a very clear beat ----------
 * G major, G - D - Em - C. Built so the beat is obvious by ear alone:
 *   kick on every beat (loud), clap on 2 and 4, ONE crisp hi-hat exactly
 *   between the beats ("boom - tss - clap - tss"), and an octave bass
 *   that bounces low-high on every 8th note.
 * On top: bouncy off-beat piano chords and a bright synth melody. */
static void InfiniteSongStep(Audio *a, int bar, int pos)
{
    const int roots[CHORDS] = { 43, 38, 40, 36 };          /* G2 D2 E2 C2 */
    const int chords[CHORDS][3] = {
        { 62, 67, 71 },     /* G:  D G B  */
        { 62, 66, 69 },     /* D:  D F# A */
        { 64, 67, 71 },     /* Em: E G B  */
        { 64, 67, 72 },     /* C:  E G C  */
    };
    const int melody[SONG_BARS][8] = {
        { 71, -1, 74, -1, 79, -1, 78, 74 },
        { 76, -1, 74, -1, 69, -1, -1, -1 },
        { 71, -1, 74, -1, 76, -1, 79, 76 },
        { 74, -1, 72, -1, 71, -1, -1, -1 },
        { 79, -1, 79, 78, 76, -1, 74, -1 },
        { 78, -1, 76, -1, 74, -1, 69, -1 },
        { 71, 74, 76, -1, 79, -1, 81, -1 },
        { 79, -1, 76, -1, 74, -1, -1, -1 },
    };
    int c = bar % CHORDS;

    if (pos == 4 || pos == 12) a->snare.env = 1.0f;                 /* clap */
    if (pos % 4 == 2) {                                             /* "tss" + piano */
        a->hat.env = 1.0f;
        PlayChord(a, chords[c], 0.8f);
    }
    if (pos % 2 == 0) {                                             /* octave bass */
        Play(&a->bass, roots[c] + ((pos % 4 == 2) ? 12 : 0), 1.0f);
    }
    if (pos % 2 == 0 && melody[bar][pos / 2] >= 0) {
        Play(&a->lead, melody[bar][pos / 2], 1.0f);
    }
}

/* ---------- SONG_HARDCORE: boss battle ----------
 * D minor, Dm - Bb - Eb - A. Eb (a half step above D) and A major (with
 * the leading tone C#) are what make it sound dark and threatening.
 *   - a distorted bass "chugging" on every 16th note
 *   - heavy power-chord stabs (two detuned, distorted saws per note)
 *   - a slow, menacing distorted lead
 *   - big snare on 2 and 4, double kicks at the end of each bar, a huge
 *     impact every 4 bars and a snare roll before the loop starts again */
static void HardcoreSongStep(Audio *a, int bar, int pos)
{
    const int roots[CHORDS] = { 38, 34, 39, 33 };          /* D2 Bb1 Eb2 A1 */
    const int power[CHORDS][3] = {
        { 50, 57, 62 },     /* D5:  D A D   (power chord: root, fifth, octave) */
        { 46, 53, 58 },     /* Bb5: Bb F Bb */
        { 51, 58, 63 },     /* Eb5: Eb Bb Eb */
        { 45, 52, 57 },     /* A5:  A E A   */
    };
    const int melody[SONG_BARS][8] = {
        { 74, -1, -1, -1, 77, -1, 76, -1 },
        { 74, -1, -1, -1, 70, -1, -1, -1 },
        { 75, -1, -1, -1, 74, -1, 70, -1 },
        { 73, -1, -1, -1, 76, -1, -1, -1 },     /* C# : the "danger" note */
        { 81, -1, -1, -1, 82, -1, 81, -1 },
        { 77, -1, -1, -1, 74, -1, 77, -1 },
        { 79, -1, -1, -1, 82, -1, 79, -1 },
        { 76, -1, 73, -1, 69, -1, -1, -1 },
    };
    int c = bar % CHORDS;

    if (pos == 0 && bar % 4 == 0) Kick(a, 1.0f, 1.8f);             /* big impact */
    if (pos == 14 || pos == 15)   Kick(a, 0.55f, 0.8f);             /* double kick */
    bool roll = (bar == SONG_BARS - 1 && pos >= 12);                /* snare roll */
    if (pos == 4 || pos == 12 || roll) {
        a->snare.freq = 180.0f;
        a->snare.env = (roll && pos != 12) ? 0.45f + 0.15f * (pos - 12) : 1.0f;
    }
    if (pos % 2 == 0) a->hat.env = 0.5f;
    Play(&a->bass, roots[c] + ((pos == 7 || pos == 15) ? 12 : 0),
         (pos % 4 == 0) ? 1.0f : 0.7f);                             /* chug */
    if (pos == 0)  PlayChord(a, power[c], 1.0f);
    if (pos == 10) PlayChord(a, power[c], 0.7f);
    if (pos % 2 == 0 && melody[bar][pos / 2] >= 0) {
        Play(&a->lead, melody[bar][pos / 2], 1.0f);
    }
}

/* ---------- Public functions ---------- */

void SongSetSound(Audio *a, SongId song)
{
    /* Decay times in seconds:  kick  punch  snare  hat    bass   lead   chord */
    const float decays[SONG_COUNT][7] = {
        /* NORMAL   */        { 0.10f, 0.02f, 0.06f, 0.025f,0.45f, 0.45f, 1.10f },
        /* INFINITE */        { 0.13f, 0.03f, 0.07f, 0.03f, 0.10f, 0.22f, 0.10f },
        /* HARDCORE */        { 0.15f, 0.035f,0.13f, 0.02f, 0.06f, 0.50f, 0.45f },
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

float SongSynthSample(Audio *a)
{
    /* Kick: a sine wave whose pitch drops quickly -> "boom". */
    a->kick.freq = 48.0f + 110.0f * a->kickPitch;
    a->kickPitch *= a->kickPitchDecay;
    float kick = Sine(StepPhase(&a->kick)) * a->kick.env;

    float noise = SynthNoise(&a->noiseState);
    float hat = noise * a->hat.env;     /* hi-hat / shaker: a short noise burst */

    float snare, bass, lead, chord = 0.0f, mix;
    switch (a->song) {
        case SONG_INFINITE: {
            snare = noise * a->snare.env;                               /* clap */
            float p = StepPhase(&a->bass);
            bass = (0.6f * Triangle(p) + 0.4f * Saw(p)) * a->bass.env;
            lead = Square(StepPhase(&a->lead)) * a->lead.env;           /* bright synth */
            for (int i = 0; i < 3; i++) {                               /* piano-ish */
                float q = StepPhase(&a->chord[i]);
                chord += (Sine(q) + 0.5f * Sine(2.0f * q) + 0.25f * Sine(3.0f * q)) * a->chord[i].env;
            }
            mix = kick * 0.92f + snare * 0.28f + hat * 0.11f + bass * 0.26f
                + lead * 0.12f + chord * 0.07f;
            break;
        }
        case SONG_HARDCORE: {
            snare = (noise * 0.7f + Sine(StepPhase(&a->snare)) * 0.3f) * a->snare.env;
            bass = Drive(Saw(StepPhase(&a->bass)) * a->bass.env, 3.0f);
            lead = Drive((Saw(StepPhase(&a->lead)) + Saw(StepPhase2(&a->lead, 1.004f))) * 0.5f
                         * a->lead.env, 2.5f);
            for (int i = 0; i < 3; i++) {                               /* "brass" */
                Voice *v = &a->chord[i];
                chord += (Saw(StepPhase(v)) + Saw(StepPhase2(v, 1.007f))) * 0.5f * v->env;
            }
            chord = Drive(chord, 1.5f) * 1.6f;
            mix = kick * 1.00f + snare * 0.36f + hat * 0.06f + bass * 0.24f
                + lead * 0.12f + chord * 0.12f;
            break;
        }
        default: {
            /* Rim click: mostly a short woody tone. */
            snare = (noise * 0.4f + Sine(StepPhase(&a->snare)) * 0.6f) * a->snare.env;
            float p = StepPhase(&a->bass);                              /* warm sub */
            bass = (Sine(p) + 0.2f * Sine(2.0f * p)) * a->bass.env;
            float q = StepPhase(&a->lead);                              /* music box */
            lead = (Sine(q) + 0.08f * Sine(3.0f * q)) * a->lead.env;
            /* Electric piano with a slow "tremolo" (volume wobble, twice
             * per beat, taken from the music clock). */
            float tremolo = 0.88f + 0.12f * sinf(TWO_PI * (float)(a->beatPos * 2.0));
            for (int i = 0; i < 3; i++) {
                float r = StepPhase(&a->chord[i]);
                chord += (Sine(r) + 0.25f * Sine(2.0f * r)) * a->chord[i].env;
            }
            chord *= tremolo;
            /* Vinyl crackle: a rare random click (about 20 per second). */
            float crackle = (fabsf(noise) > 0.9995f) ? noise : 0.0f;
            mix = kick * 0.70f + snare * 0.20f + hat * 0.05f + bass * 0.40f
                + lead * 0.18f + chord * 0.085f + crackle * 0.06f;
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
