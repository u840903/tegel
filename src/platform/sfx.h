// Sound effects: paddle hit, brick broken, explosion. Made with the Playdate
// synth (no recordings), on their own channel at SFX_VOLUME, so their balance
// against the music (MUSIC_VOLUME) can be judged and tuned. See
// docs/designs/music.md.

#ifndef TEGEL_PLATFORM_SFX_H
#define TEGEL_PLATFORM_SFX_H

#include "core/types.h"

// Builds the synths. Call once from kEventInit.
void sfx_init(void);

// Once per frame after game_step: plays at most one sound of each kind.
void sfx_frame(const EventList* events);

// Once per frame: the LEVEL CLEAR and YOU WIN tallies' ticks and dings, and
// the YOU WIN fireworks' pops.
void sfx_screens(const Game* game);

#endif
