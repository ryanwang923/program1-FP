/*
 * audio.h - Music synthesized in real time (no audio files).
 *
 * How it works:
 *   - raylib plays an AudioStream: a queue of small sample buffers.
 *   - Every frame, AudioUpdate() checks whether raylib has finished
 *     playing one of the buffers and, if so, fills it with newly
 *     computed samples (drums, bass, chords, melody - see songs.h).
 *   - The synthesizer counts time in BEATS (beatPos), not seconds, so
 *     changing the BPM (tempo) for a new level is seamless.
 *   - The game asks AudioMusicBeat() "which beat is the player hearing
 *     right now?" and moves the snake on that beat. Because the music
 *     itself is the clock, the snake can never drift away from it.
 *
 * Why not raylib's audio callback? Its callback has no "user data"
 * pointer, so it could only reach the synthesizer through a global
 * variable, which this project does not use. Refilling the buffers
 * from the game loop (polling) avoids that.
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: listening to the desktop and web builds, checking that
 * kicks line up with the on-screen beat pulse, and changing the BPM.
 */
#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>
#include "raylib.h"

/* One synthesizer voice: an oscillator with a decaying volume envelope. */
typedef struct {
    float phase;    /* position inside one wave cycle, 0..1 */
    float phase2;   /* second, slightly detuned oscillator (supersaw chords) */
    float freq;     /* frequency in Hz */
    float env;      /* current loudness, set to 1 on a new note, then decays */
    float decay;    /* env is multiplied by this every sample (0..1) */
} Voice;

/* Short sound effects, synthesized once at startup. */
typedef enum {
    SFX_EAT = 0,
    SFX_BOOSTER,
    SFX_CRASH,
    SFX_LIFE_LOST,
    SFX_TAP_PERFECT,    /* short bright tick for a PERFECT tap */
    SFX_TAP_GOOD,       /* short soft tick for a GOOD tap */
    SFX_LEVEL_UP,
    SFX_WIN,
    SFX_MENU,
    SFX_COUNT
} SfxId;

/* Which song the synthesizer plays (see songs.h). All keep the kick on
 * every beat. Each song also has its own set of sound effects. */
typedef enum {
    SONG_NORMAL = 0,    /* melodic progressive house: normal game */
    SONG_INFINITE,      /* tropical 3-3-2 marimba groove: Infinite Version */
    SONG_HARDCORE,      /* sassy pop / R&B with finger snaps: Hard Core */
    SONG_COUNT
} SongId;

typedef struct {
    bool ready;             /* audio device opened successfully */
    SongId song;            /* song chosen by AudioMusicStart */
    AudioStream stream;     /* raylib stream the music is written into */
    short *buffer;          /* AUDIO_BUFFER_FRAMES samples, malloc'd */
    bool playing;           /* music running (not stopped) */
    bool paused;

    double beatPos;         /* beat position of the NEXT sample to be computed */
    float bpm;              /* tempo in beats per minute */
    long sixteenth;         /* last 16th note that triggered drums / notes */

    Voice kick, snare, hat, bass, lead;
    Voice chord[3];         /* three notes of a chord (pad / stab / organ) */
    float kickPitch;        /* extra pitch at the start of a kick ("thump") */
    float kickPitchDecay;
    unsigned int noiseState;/* state of the noise generator (for drums) */

    double stallTimer;      /* seconds the music has not advanced while playing */

    Sound sfx[SONG_COUNT][SFX_COUNT];   /* sound effects, one set per song */
    bool sfxLoaded;
} Audio;

/* Opens the audio device and creates the stream and sound effects.
 * If no audio device is available the game still runs, silently. */
void AudioInit(Audio *audio);
void AudioClose(Audio *audio);

/* Starts `song` from beat 0 (the count-in bar) at `bpm`. */
void AudioMusicStart(Audio *audio, SongId song, float bpm);
void AudioMusicStop(Audio *audio);
void AudioMusicSetPaused(Audio *audio, bool paused);
void AudioMusicSetBpm(Audio *audio, float bpm);

/* Refills the stream buffers. Call once per frame. */
void AudioUpdate(Audio *audio);

/* Estimated beat the player is hearing right now
 * (beatPos minus the samples still waiting in the buffers). */
double AudioMusicBeat(const Audio *audio);

/* True if the music clock can be trusted (device works and the stream
 * is really being played). If false, the game falls back to a timer. */
bool AudioMusicClockOk(const Audio *audio);

void AudioPlaySfx(Audio *audio, SfxId id);

#endif /* AUDIO_H */
