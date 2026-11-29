// Visual effects: brick flash, particles, screen shake, paddle squash, ball
// trail and the lost-life screen flash. Effect state lives here, never in the
// core. See docs/designs/tegel.md, Technical Plan §10.
#ifndef TEGEL_FX_H
#define TEGEL_FX_H

#include "core/types.h"
#include "platform/pd.h"

// Create the effect bitmaps. Called once from kEventInit.
void fx_init(void);

// Once per frame, after game_step and before render_sync: advance the
// effects, then start new ones from this frame's events.
void fx_frame(const Game* game, const EventList* events);

// Direct drawing, called by render.c's overlay after the sprites are drawn.
// Draw one ball's trail and return `area` grown to cover it (the caller adds
// the ball and marks the whole area dirty once).
LCDRect fx_draw_trail(int ball, LCDRect area);
// Draw the particles and mark each one dirty.
void fx_draw_particles(void);

// Queries for render.c.
bool fx_brick_flashing(int row, int col);
// Squash animation frame 0..FX_SQUASH_FRAMES-1, or -1 when the paddle is not squashed.
int fx_paddle_squash_frame(void);

// The capsule banner to show: its PowerKind and how far it has run, 0 at the
// start to FX_BANNER_FRAMES - 1 at the end. False when no banner is up.
bool fx_banner(int* kind, int* elapsed);

// Active particles, for the debug overlay.
int fx_particle_count(void);

// The finale's shockwave ring, in world coordinates. False when there is none.
bool fx_finale_ring(float* x, float* y, float* radius, int* width);

// The particles through the finale's camera: world (cx, cy) lands on screen
// (screen_cx, screen_cy), everything scaled by zoom. No dirty rects: camera
// mode repaints the whole playfield.
void fx_draw_particles_camera(float cx, float cy, float zoom, float screen_cx, float screen_cy);

#endif
