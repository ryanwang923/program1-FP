/*
 * songs.h - The three songs played by the synthesizer in audio.c.
 *
 * Every song is a count-in bar ("1, 2, 3, 4") followed by an 8-bar loop
 * on a 16th-note grid. In EVERY song the kick drum lands exactly on each
 * beat, because the kick is what the player taps along with.
 *
 *   SONG_NORMAL    melodic progressive-house / future-bass style
 *                  (F#m - D - A - E): pumping supersaw chords, off-beat
 *                  bass, a plucked lead melody, claps and open hi-hats.
 *   SONG_INFINITE  tropical / dancehall-pop style (Bm - Em - G - A) built
 *                  on the "3-3-2" rhythm: marimba riff, bass on the same
 *                  3-3-2 accents, ghost kicks, claps and a shaker.
 *   SONG_HARDCORE  sassy pop / R&B style (Gm - Eb - Cm - D): finger snaps,
 *                  a funky staccato bass, a staccato synth riff, organ
 *                  chord stabs and rolling hi-hats.
 *
 * All melodies, riffs and bass lines are original; only the general
 * style of each song follows a well-known pop genre.
 *
 * AI disclosure: songs composed and coded with Claude (Anthropic).
 * Checked by: listening to all three songs in the desktop and web builds
 * and checking that the kick stays on the on-screen beat at every tempo.
 */
#ifndef SONGS_H
#define SONGS_H

#include "audio.h"

/* ---------- Small synthesizer helpers (also used by the effects) ---------- */

/* Frequency in Hz of a MIDI note number (69 = A4 = 440 Hz). */
float SynthNoteToFreq(int midiNote);

/* Per-sample multiplier so a sound falls to ~37% after `seconds`. */
float SynthDecayFor(float seconds);

/* Pseudo-random noise in [-1, 1]; the state is owned by the caller. */
float SynthNoise(unsigned int *state);

/* Marimba-like wave (sine + quieter 4th harmonic) at `phase` 0..1. */
float SynthMarimba(float phase);

/* ---------- Songs ---------- */

/* Sets the decay time of every instrument for `song`. */
void SongSetSound(Audio *a, SongId song);

/* Starts the drums / notes of 16th note number `sixteenth`. */
void SongTriggerSixteenth(Audio *a, long sixteenth);

/* Computes the next sample of the current song, in [-1, 1]. */
float SongSynthSample(Audio *a);

#endif /* SONGS_H */
