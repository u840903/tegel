# Stage 9: Implementation Readiness Test

* **Target:** [docs/designs/tegel.md](docs/designs/tegel.md), DetailedRange lines 450–844.
* **Reviewers:** each ran in parallel with a fresh context:
  * egm-implementation-readiness (readiness standard)
  * egm-codebase-details (readiness standard, checked against SDK 3.1.2)
  * egm-style
* **Context read:**
  * `concepts_brief.md`
  * the SDK headers
  * `common.mk`, `setup.c`
  * the Hello World and Sprite Game examples
  * both *Inside Playdate* manuals
  * [intermediate_zoom_out_report.md](intermediate_zoom_out_report.md)
* **Date:** 2026-11-28

## Verdict

**Not ready as written.** It becomes ready after one fix pass: the Stage 8 "Apply" and "reduced form" items, plus the SDK and build findings below. The document has not been edited since Stage 5, so none of the approved fixes are in it yet.

**SDK accuracy:** every Playdate function, constant, path and size the plan names exists in SDK 3.1.2. The doc's claims about `common.mk` are correct. That covers:

* the `CLANGFLAGS` order
* `UDEFS` not reaching the Simulator build
* the binaries copied into `Source/`
* `rename` overwriting its target
* the 3-item menu limit
* the Simulator data folder `Disk/Data/<bundleID>`
* the card and icon sizes
* the image-table naming

The problems are in what the plan leaves out or gets subtly wrong.

| Milestone | Ready? | Blocked by |
|---|---|---|
| M0 | Almost | R1, R2, R3, R4, R6 |
| M1 | Almost | R7, R8, R9, R10 |
| M2 | No | R11, R14, R15 |
| M3 | With R14, R16 | R14, R16 |
| M4 | Yes | R11 (exam wording) |
| M5 | No | R12, R13, R17, R18, R19 |
| M6 | Almost | R20 |

## 🔴 Blocker

**R11. Exams depend on tools built later.**

* **Where:** lines 704, 746, 768; §14 lines 295–302.
* **Raised by:** Readiness B1, Style B1.
* **The problem:**
  * The M2 exam needs Fast start, but `debug.c` is only built in M5.
  * The M4 exam needs the stress scene, which is also M5.
  * §14 claims replay and sprite cost are checked in M0/M1.
  * The M2 session would have to decide where Fast start lives. The current answer (debug code writing into the game state) breaks replay.
* **Fix (Stage 8 reduced form):**
  * `Settings.fast_start` and `Settings.stress` are applied by the core.
  * Fast start is built in M2.
  * New step "M2.5", right after the M2 exam: overlay, frame log, stress scene, record and replay.
  * Rewrite §14 and the M4 exam to match.

## 🟡 Major

### Build and toolchain (verified against `common.mk`)

**R1. `SRC` must use paths from the project root, and `VPATH` doesn't help.**

* **Where:** line 509. Raised by Readiness M1 and Codebase M1.
* **The problem:** the Simulator rule compiles `$(SRC)` as written (common.mk:166–167). Also, a new level currently needs a Makefile edit, which breaks Goal 8.
* **Fix:** `SRC = $(wildcard src/*/*.c)` style, with paths from the root. Drop `VPATH`.

**R2. No include path for `src/`.**

* **Where:** line 509. Raised by Codebase M2 and a Readiness nit.
* **Fix:**
  * `UINCDIR = src`, which reaches both device and Simulator through `INCDIR`.
  * One include style, for example `#include "core/types.h"`.

**R3. The `make test` allocation grep never fails.**

* **Where:** line 517. Raised by Readiness M2, Codebase M3 and Style M5, and it also appears in every earlier stage.
* **Fix:** `if grep -rnE '\b(malloc|calloc|realloc|free)[[:space:]]*\(' src/core; then exit 1; fi`.

**R4. Warning flags differ across builds, so `make test` can pass while `make` fails.**

* **Where:** lines 511–518, 838. Raised by Readiness M3, Codebase nits and Style M4.
* **The problem:** these are missing from some builds:
  * `-Wdouble-promotion` and `-Wstrict-prototypes` are missing from test and replay
  * `-Wextra -Werror` also reaches the SDK's `setup.c`
* **Fix:**
  * Define `WARN` once and use it in all four builds.
  * Add an M0 check that `setup.c` compiles cleanly.

**R5. Stale binaries.**

* **Where:** lines 513, 836, 561. Raised by Codebase M4, M5 and a Readiness nit.
* **The problem:**
  * Switching between `make` and `make DEBUG=1` reuses old objects.
  * The Simulator dylib isn't rebuilt when only a header changes (common.mk:166), so tuning `config.h` has no effect in the Simulator.
* **Fix:**
  * Separate `OBJDIR` for `DEBUG=1`.
  * After the include, add `$(OBJDIR)/pdex.dylib: $(wildcard src/*.h src/*/*.h) Makefile`.

**R6. The M0 build has gaps.**

* **Where:** lines 516–519, 543, 627. Raised by Codebase M6, Readiness M3 and Stage 8 F2.
* **The problems:**
  * `test` and `replay` written before the `include` become the default goal.
  * In M0, `src/core/*.c` matches no files.
  * `tests/test_main.c` only arrives in M1, but the M0 exam needs a test.
  * Plain `make` doesn't run the tests.
* **Fix:**
  * Put the targets after the include, and mark them `.PHONY`.
  * Use `$(wildcard …)`.
  * Move item 16 into M0.
  * `all` depends on `test`.

### C rules that would break the build

**R7. `-Wstrict-prototypes` with `-Werror`.**

* **Where:** lines 607, 720, 737. Raised by Codebase M7.
* **The problem:** `render_init()` declared with empty brackets is an error on the device build.
* **Fix:** add a rule: functions with no parameters are declared `(void)`.

**R8. Logging floats is blocked.**

* **Where:** lines 764–765. Raised by Codebase M8.
* **The problem:** a `float` passed to `logToConsole` is promoted to `double`, which `-Wdouble-promotion` with `-Werror` stops.
* **Fix:** log integers only (microseconds, or hundredths), and say so in a convention.

**R9. Steps needed before anything appears on screen are missing.**

* **Where:** lines 607–611. Raised by Codebase M9 and Readiness nits.
* **Fix:** list these in `render_init`:
  * `addSprite`
  * `setSize` or `setBounds` for sprites that only have a draw function
  * `pushContext`/`popContext` when drawing placeholder bitmaps
  * `setFont` after `loadFont`
* **Also:** `render_sync` only touches a sprite when its value changed. Otherwise all 128 brick sprites are marked dirty every frame.

### Game logic and replay

**R10. Settings timing and the crank jump.**

* **Where:** lines 592–593, 600, 618–622, 786. Raised by Readiness M4 and M5.
* **The problem:** reading settings only at game start would block the M1 sensitivity test, because M1 has no game over.
* **Fix:**
  * Take a `Settings` snapshot on each entry to Serve.
  * Discard the first crank change after `kEventResume` or an undock.
  * Fix the signatures: `game_init(Game*, level, settings, high_score)` and `game_step` with 4 arguments.

**R12. Recording start and checksum timing are undefined, and debug flags reach the core.**

* **Where:** lines 766, 777, 786, 513, 518. Raised by Readiness M6 and M7.
* **Fix:**
  * A recording starts at the first Serve frame, from `game_init`.
  * Checksum k is taken after step 250·k.
  * The git commit is stored in the header, and replay warns "different code" before it blames the platform.
  * `src/core/` never tests `TEGEL_DEBUG`. Debug behaviour reaches the core only through `Settings`.

**R13. Crank encoding error.**

* **Where:** lines 600, 775. Raised by Codebase M11.
* **The problem:** `(int16)(0.29f*100)` gives 28.
* **Fix:** keep the crank delta as `int16` hundredths of a degree in `GameInput`, and convert to float only inside `paddle_apply_crank`.

**R14. The high-score save handoff is incomplete.**

* **Where:** lines 575, 676, 721. Raised by Readiness M10 and Style M8.
* **Fix:**
  * Add `new_high_score` to `Game`.
  * A `GameEnded` event fires once on entry to GameOver or Win, and `main.c` saves on it.
  * `game_new()` starts a game and keeps `high_score`.
  * The screen shows "New high score".

**R15. Unstated rules.**

* **Where:** lines 583, 672–676, 683–684, 754. Raised by Readiness M11, Style M9, M10 and Stage 8.
* **Fix:** add these one-line guarantees:
  * LifeLost and LevelClear last N frames (`config.h`).
  * A works only in Title, Serve, GameOver and Win.
  * Docking pauses only from Serve and Play.
  * Speed belongs to the game, is not reset on a lost life, and new balls copy it.
  * The paddle only bounces balls moving down. An overlap pushes the ball up. A side hit counts as a top hit.
  * A brick hit pushes the ball out, reverses at most once per axis, and checks bricks in a fixed order.
  * The ±20° split uses constants and applies the vertical minimum.
  * All positions are centres.
  * Use one name each:
    * top speed (`BALL_SPEED_MAX`)
    * vertical minimum (`MIN_VY_RATIO`)
    * bounce table (`BOUNCE_DIRS[13]` in `physics.c`)

**R16. The save can overwrite a good score with a bad file.**

* **Where:** line 721. Raised by Codebase M10.
* **Fix:** rename only if `write` returned the full length and `close` returned 0. Otherwise log `geterr()` and keep `save.dat`.

**R17. Recordings are lost on quit or lock.**

* **Where:** lines 531–538, 766. Raised by Codebase M12 and Stage 8.
* **Fix:**
  * Flush the recording on `kEventTerminate` and `kEventPause`.
  * State that a freeze loses it.

**R18. The stress scene doesn't keep its load, and frame time isn't defined.**

* **Where:** lines 767, 162, 764, 807. Raised by Readiness M8, M9 and Style M10.
* **Fix:**
  * `Settings.stress`: bricks respawn, the bottom reflects, 3 balls stay at top speed, `MAX_PARTICLES` stay active, shake runs at the normal maximum rate.
  * A frame counts as dropped when the time from one `update()` start to the next exceeds 25 ms.
  * The overlay shows a "slow frames" counter.

**R19. A committed replay test would break on every tuning change.**

* **Where:** line 804. Raised by Readiness M12 and Stage 8 F1.
* **Fix:** a one-time M5 exam, not a permanent test.

### Author-facing parts

**R20. The art list is incomplete and sends the author to `config.h`.**

* **Where:** lines 814–829. Raised by Codebase M13 and Style M3.
* **Fix:**
  * Give every size inline: capsule, crank prompt (size and frame count), squash frames.
  * Add `launchImage.png` (400×240), which the manual says every game should have.
  * "Pure black and white, no grey".
  * `loadBitmapTable` takes the name with no suffix.

**R21. Exams and README steps the author can't follow.**

* **Where:** lines 497–502, 543, 644, 704, 730, 807, 832. Raised by Style M1 and M2.
* **Fix:**
  * Split each exam into "Claude checks" and "Author checks".
  * Give the exact menu path, file path and on-screen counter for each step.
  * Define "round" (one game from title to GameOver or Win).
  * Rename copied recordings instead of overwriting `rec.dat`.

**R22. Reduce Flashing.**

* **Where:** lines 738, 743. Raised by Codebase M14.
* **Fix:** skip the screen-invert flash, and possibly the shake, when `getReduceFlashing()` is on.

### Consistency

**R23. Mismatches across the plan.**

* **Where:** lines 452, 476, 536, 575, 653, 569. Raised by Style M7, M8, M13 and M14.
* **The problems:**
  * "All files by Claude" contradicts the author supplying the art.
  * Rule 11 still lists Crank boost permanently.
  * `main.c` calls init functions that are never declared. `fx_init` and `debug_init` are needed, because rule 2 says sprites are created only in `*_init`. Each init should be added in the milestone that creates its module.
  * `LevelError` is undefined.
  * `squash_frames` should move to `fx.c`.

## 🟢 Nits

* **Entry point:** the full `eventHandler` signature, the `_WINDLL` export wrapper, and `update` returning 1.
* **Unused parameters:** add a `(void)param;` rule for callbacks.
* **Menu default:** `setMenuItemValue(item, 1)` for the Mid default.
* **Ball placeholder:** `fillEllipse` angles 0 and 360.
* **Brick flash:** `setDrawMode(kDrawModeInverted)` instead of a second bitmap.
* **Brick sprites:** an `LCDTileMap` is possible instead of 128 sprites. Record the choice either way.
* **FPS:** `display->getFPS` already exists.
* **`.gitignore`:** add `*.dSYM`.
* **Device copy steps:** the "Reboot to Data Disk" menu path and the device folder name aren't in the SDK docs. Check them on the device. `pdutil` is an alternative.
* **Opening the game:** name the Simulator app instead of relying on `open Tegel.pdx`.
* **`make debug` vs `make DEBUG=1`:** `common.mk`'s own `make debug` is not `make DEBUG=1`. Say so in `CLAUDE.md`.
* **Code style:**
  * `roundf(delta * 100.0f) / 100.0f`, not `×`
  * return types for `ball_step` and `level_check`
  * numbers without spaces
  * units in `config.h`
  * `MAX_BALLS = 3` stated explicitly
* **Numbering:** item 15 is a stub and 30a is out of sequence. Renumber them.
* **Naming:** `spawn_multiball` → `game_spawn_multiball`. One name for the lives bonus (`LIFE_BONUS`).
* **Filler and unprovable claims:** remove "just", "at all", "most likely to have subtle bugs".
* **Leftover boost code:** list exactly what is removed with Crank boost.
* **M1 bottom bounce:** a temporary `config.h` flag, deleted in M2.

## Traceability

| Raw finding | Consolidated |
|---|---|
| Readiness B1, Style B1 | R11 |
| Readiness M1, Codebase M1 | R1 |
| Codebase M2, Readiness nit | R2 |
| Readiness M2, Codebase M3, Style M5 | R3 |
| Readiness M3, Style M4, Codebase nit | R4 |
| Codebase M4, M5, Readiness nit | R5 |
| Codebase M6, Readiness M3, Stage 8 F2 | R6 |
| Codebase M7 | R7 |
| Codebase M8 | R8 |
| Codebase M9, Readiness nits | R9 |
| Readiness M4, M5 | R10 |
| Readiness M6, M7 | R12 |
| Codebase M11, Style M6 | R13 |
| Readiness M10, Style M8 | R14 |
| Readiness M11, M13, Style M9, M10 | R15 |
| Codebase M10 | R16 |
| Codebase M12 | R17 |
| Readiness M8, M9, Style M10 | R18 |
| Readiness M12 | R19 |
| Codebase M13, Style M3 | R20 |
| Style M1, M2 | R21 |
| Codebase M14 | R22 |
| Style M7, M8, M13, M14 | R23 |

**One item needs the author:** what an M1 crank no-go means (Readiness M13 = Critic C2).
