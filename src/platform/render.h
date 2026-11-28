#ifndef TEGEL_RENDER_H
#define TEGEL_RENDER_H

#include "core/types.h"
#include "pd_api.h"

// Create placeholder bitmaps and every sprite. Called once from kEventInit.
void render_init(LCDFont* font);

// Move and show sprites to match the game, then draw them.
void render_sync(const Game* game);

#endif
