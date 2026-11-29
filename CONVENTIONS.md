# Tegel conventions

Every Claude session follows these rules. The design is in [docs/designs/tegel.md](docs/designs/tegel.md).

1. **Core vs platform.** `src/core/` never includes `pd_api.h` and never tests `TEGEL_DEBUG`. Debug behaviour reaches the core only through fields in `Settings`.
2. **No allocation during play.**
   - `src/core/` never allocates. It uses static arrays.
   - In `src/platform/`, the following are called only from `*_init` functions:
     - `newSprite`, `newBitmap`
     - `loadBitmap`, `loadBitmapTable`, `loadFont`
     - `realloc`
     - `formatString`
     - `sample->newSampleFromData`, `sample->freeSample`, `sampleplayer->newPlayer`. One exception: `speech_set_voice` may free and re-create the two speech samples. Only the debug Voice screen calls it, while the game is frozen.
3. **`float` only.** Use `f` suffixes on constants and never use `double`. Logs and overlay numbers are whole numbers (for example microseconds or hundredths), because `-Wdouble-promotion -Werror` rejects floats passed to `logToConsole`.
4. **Fixed step.** One fixed step per frame, with speeds in px/frame. Game logic never uses elapsed time.
5. **Balls are a list.** Always use `balls[]` and `ball_count`. Never assume one ball.
6. **Game logic never draws.** It emits events. Effect state (flash, squash, shake, trail, particles) lives in `src/platform/fx.c`.
7. **Tuning numbers live in `src/config.h`.** When the design doc and `config.h` disagree, `config.h` wins.
8. **Real SDK functions only.** Use only functions declared in the SDK 3.1.2 headers in `$PLAYDATE_SDK_PATH/C_API/pd_api/`. Check the header before using a function.
9. **No "Breakout".** Never use the word in file names, code or on-screen text.
10. **Before a device build:**
    - `make` passes. It runs `make test` first.
    - The game runs in the Simulator.

    Commit at the end of each milestone.
11. **Menu items.** At most 3 system menu items: Sensitivity, Music, and Debug in debug builds. That is the limit: a new setting must replace one or live inside the Debug menu. Crank boost was removed after M1. It is always on, set by `CRANK_BOOST` in `config.h`.
12. **No trig in `src/core/`.** No `sinf`, `cosf` or `atan2f`. Use the constant tables.
13. **Empty parameter lists.** Functions without parameters are declared `(void)`. Unused callback parameters get `(void)param;`.
14. **Include paths.** Includes are written from `src/`, for example `#include "core/types.h"`.
15. **`src/speech/` is plain C, like the core.** No `pd_api.h` and no `TEGEL_DEBUG`. It never allocates (`make test` checks this). It may use `cosf` and `expf`, because speech is not part of replays.
