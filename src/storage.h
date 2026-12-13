/*
 * storage.h - Saving and loading the high score.
 *
 * Desktop: a small text file (highscore.txt) next to the program.
 * Web:     the browser's localStorage (a file would be lost on reload).
 *
 * AI disclosure: initial version drafted with Claude (Anthropic).
 * Checked by: setting a high score, restarting the program / reloading
 * the page, and checking that the score is still shown.
 */
#ifndef STORAGE_H
#define STORAGE_H

/* Returns the saved high score, or 0 if there is none yet. */
int StorageLoadHighScore(void);

/* Saves `score` as the new high score. */
void StorageSaveHighScore(int score);

#endif /* STORAGE_H */
