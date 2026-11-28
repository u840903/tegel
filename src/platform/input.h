#ifndef TEGEL_INPUT_H
#define TEGEL_INPUT_H

#include "core/types.h"

void input_init(void);

// Throw away the next crank change, e.g. after the system menu closes.
void input_discard_next_crank(void);

// Read this frame's input from the Playdate.
void input_read(GameInput* input);

#endif
