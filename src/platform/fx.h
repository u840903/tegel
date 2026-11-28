// Visual effects: brick flash, particles, screen shake, paddle squash, ball
// trail and the lost-life screen flash. Effect state lives here, never in the
// core. See docs/designs/tegel.md, Technical Plan §10.
#ifndef TEGEL_FX_H
#define TEGEL_FX_H

#include "core/types.h"

// Create the trail sprites. Called once from kEventInit.
void fx_init(void);

// Once per frame, after game_step and before render_sync: advance the
// effects, then start new ones from this frame's events.
void fx_frame(const Game* game, const EventList* events);

// Draw the particles onto the frame. Call right after the sprites are drawn.
void fx_draw_particles(void);

// Queries for render.c.
bool fx_brick_flashing(int row, int col);
bool fx_paddle_squashed(void);

// Active particles, for the debug overlay.
int fx_particle_count(void);

#endif
