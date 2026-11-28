// High score save file format. Pure C, tested on the Mac.
// One text line: "TEGEL <version> <high score> <checksum>\n".
// See docs/designs/tegel.md, Technical Plan §11.
#ifndef TEGEL_SAVE_FORMAT_H
#define TEGEL_SAVE_FORMAT_H

#include <stddef.h>

#define SAVE_VERSION     1
#define SAVE_MAX_BYTES   48
#define SAVE_MAX_SCORE   999999999

// Write the save line into buf. Returns its length (no NUL counted),
// or 0 if the score is out of range or buf is too small.
int save_encode(int high_score, char* buf, size_t len);

// Read a save line. Returns the high score, or 0 for anything missing,
// damaged or unknown. buf need not be NUL-terminated.
int save_decode(const char* buf, size_t len);

#endif
