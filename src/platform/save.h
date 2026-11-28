// High score file. See docs/designs/tegel.md, Technical Plan §11.
#ifndef TEGEL_SAVE_H
#define TEGEL_SAVE_H

// Read the saved high score. Returns 0 if there is no save or it is damaged.
int save_read(void);

// Save the high score: write save.tmp, then rename it over save.dat only if the
// whole write and the close succeeded. On failure, log and keep the old save.
void save_write(int high_score);

#endif
