/*
 * songs.h - The three songs played by the synthesizer in audio.c.
 *
 * Every song is a count-in bar ("1, 2, 3, 4") followed by an 8-bar loop
 * on a 16th-note grid. In EVERY song the kick drum lands exactly on each
 * beat, because the kick is what the player taps along with.
 *
 *   SONG_NORMAL    relaxing lo-fi (Fmaj7 - Em7 - Dm7 - Cmaj7): soft kick,
 *                  electric piano, warm sine bass, rim clicks, a quiet
 *                  music-box melody and vinyl crackle.
 *   SONG_INFINITE  catchy pop with a very clear beat (G - D - Em - C):
 *                  loud kick, clap on 2 and 4, one crisp hi-hat between
 *                  the beats, bouncing octave bass, piano and synth lead.
 *   SONG_HARDCORE  boss battle (Dm - Bb - Eb - A): distorted 16th-note
 *                  bass, heavy power-chord stabs, a menacing lead, double
 *                  kicks, impacts and snare rolls.
 *
 * All melodies, chords and bass lines are original.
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
