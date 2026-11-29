// Promo mode: the game plays itself through a staged scene, for recording a
// promo video. Plain C (no Playdate calls), so tools/promo_sim.c runs the same
// scene on the Mac to pick the best take. Used only in `make PROMO=1` builds.
#ifndef TEGEL_PROMO_H
#define TEGEL_PROMO_H

#include "core/types.h"

// The take the promo build plays: the best one `make promo-sim` found (Vault
// at 10.9 s, MULTIBALL, FIREBALL, LASER, MULTIBALL to 6 balls, UNSTOPPABLE;
// the laser runs out at 26.5 s; the last brick alone 3.7 s, then the finale;
// a ball breaks it at 41.4 s). The bot plays the same way throughout.
#ifndef PROMO_TAKE
#define PROMO_TAKE 18224u
#endif

// The take: everything that varies between runs comes from this number.
void promo_reset(unsigned take);

// One frame: the bot's input, then game_step. Stages the scene on the first
// serve (Level 3, a set speed) and starts over at the title.
void promo_frame(Game* game, EventList* events);

#endif
