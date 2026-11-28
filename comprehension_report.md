# Stage 6: Comprehension Test

* **Target:** [docs/designs/tegel.md](docs/designs/tegel.md). FeatureRange is lines 1–449, DetailedRange is 450–844.
* **Reviewer:** egm-comprehension (fresh context), applying the re-implementation standard.
* **Context read:**
  * the design doc
  * `concepts_brief.md`
  * the SDK 3.1.2 headers
  * `common.mk` and `setup.c`
  * *Inside Playdate with C*
* **Date:** 2026-11-28

## Verdict

**Not yet re-implementable.** The architecture, build approach, API choices and scope are clear, and mostly checked against the SDK. But two fresh AI sessions would still write different physics, state timing, file formats and frame-time measurements. Exact replay is the main debugging tool in this design, so those differences also undermine Goal 9.

About two pages of precise rules would close the gaps:

* collision and bounce algorithm
* state table with durations and inputs
* coordinates
* speed rules
* save and recording byte formats
* frame-time definition
* Makefile source paths
* milestone order for Fast start and Stress

**Confirmed against the SDK by the reviewer:**

* `rename` overwrites the target, and the system menu allows at most 3 items.
* These calls exist: `kFileReadData`, `kFileWrite`, `geterr`, `setOffset`, `setInverted`, `addOptionsMenuItem`, `addCheckmarkMenuItem`, `drawFPS`, `getElapsedTime`, `resetElapsedTime`, `getCrankChange`, `isCrankDocked`, `logToConsole` and `setRefreshRate`.
* The `CLANGFLAGS =` trap is real.

## 🔴 Blockers

**B1. The Makefile layout breaks the Simulator build** (line 509)

* `common.mk` passes `$(SRC)` straight to clang for the Simulator library. File names found through `VPATH` alone would fail.
* Fix:
  * `SRC` entries are paths from the project root, for example `src/core/game.c`.
  * State the include paths: `UINCDIR` and the `-I` flags in `CLANGFLAGS`.

**B2. LifeLost and LevelClear have no exit rule** (lines 219–222, 575, 672–675)

* Nothing says whether these states end on a timer, a button or right away. The "state timer" field is never defined.
* Fix: give each state its duration in frames (a `config.h` constant), and define the state timer as frames spent in the current state.

**B3. The paddle bounce mapping is under-specified** (lines 210, 583)

* Not stated:
  * how the hit offset maps to one of the 13 table entries
  * which sign means left
  * whether only balls moving down bounce
  * what a hit on the paddle's side does
* A fast paddle can move about 650 px in one frame at High sensitivity. "The paddle swallows the ball" is a known failure from the brief, and the design doesn't handle it.
* Fix: give the exact formula, the downward-only rule, and how a fast paddle move is handled, for example a swept test.

**B4. The brick collision response is undefined** (lines 209, 683–684)

* Not stated:
  * which axis to reverse
  * what happens when the ball hits a single brick's outside corner
  * whether the ball is pushed out of the brick
  * the order of the brick, wall and paddle checks within a sub-step
* Fix: write the algorithm as 5–8 numbered steps.

**B5. "Frame time" is not defined** (lines 44, 162, 275, 764)

* Measuring the work inside `update()` misses the time the display update takes. Measuring the time between `update()` calls always gives about 20.0 ms.
* Fix: define exactly which interval is measured, where the reset and the read happen, and whether "over 20 ms" has a tolerance.

## 🟡 Major

| ID | Gap | Lines | Fix |
|---|---|---|---|
| M1 | Save checksum algorithm, prefix/version split and newline rule undefined | 265, 712–713 | Exact grammar and checksum formula |
| M2 | Recording byte layout missing: header fields, frame count, flag bits, endianness, and the checksum block counted in 120 KB | 277, 775–777 | Byte-level table, little-endian |
| M3 | `game_init` takes no level or settings, but replay needs both. The frame recording starts on is unclear. A mid-recording sensitivity change drifts | 277, 591, 786 | Fix the signature, define the start frame, store settings per frame or block changes while recording |
| M4 | Speed rules: per ball or per game, reset on life lost, inheritance by new multiball balls, Fast start after a life is lost | 191, 554, 568, 673 | State each rule |
| M5 | Multiball ±20° relative to what? No trig allowed, so constants are needed. Can break the 30% vertical minimum. No tie-break for "highest ball" | 234, 754 | Constant rotation, clamp, tie-break |
| M6 | `new_high_score` missing from `Game`. No rule for how the platform knows when to save | 227, 268, 676 | Add the field. Save on the frame the state becomes GameOver or Win |
| M7 | Pause outside Play and Serve undefined. What A and B do in each state | 223, 674 | State table |
| M8 | Sprite ownership conflicts: `squash_frames` is in the core, and the brick flash fights brick visibility | 253, 569, 609, 738, 741 | One owner per sprite group. Squash moves to `fx` |
| M9 | Stress scene ends before 120 s. Unclear whether `debug.c` writes `Game` directly | 280, 767 | Define the rules and where the code lives |
| M10 | Milestone order: the M2 exam needs Fast start and the M4 exam needs Stress, but both arrive in M5 | 704, 746, 760–768 | Move them earlier |
| M11 | The allocation grep lacks `-r`, so it errors on every run, and it matches comments | 292, 517 | Exact command and exit-code logic |
| M12 | Test build lacks `-Wdouble-promotion`. `-Wextra -Werror` in `UDEFS` also applies to the SDK's `setup.c` | 287, 518, 838 | Add the flag, plus an M0 check or an exception for SDK files |
| M13 | Goal 7 points to the brief's longer checklist, not §10 | 48, 252–259 | Make §10 the only checklist |
| M14 | Coordinates undefined: centre or top-left, top wall at 0 or 16, when a ball is lost, capsule size, spawn point and catch test | 186–193, 199, 233, 571 | Coordinates paragraph |
| M15 | Order of work inside `game_step` undefined (paddle, balls, capsule, removing lost balls), and exact replay depends on it | 159, 583 | Numbered step order |

## 🟢 Nits

* **N1:** `game_step` takes 3 arguments at line 159 but 4 at line 592.
* **N2:** the life-lost flash is "once" at line 259 but "2 frames" at line 743.
* **N3:** Goal 3 still says "50 or 30 fps".
* **N4:** `ceil(speed / 2.5)` should be `ceilf` and `2.5f`.
* **N5:** jargon is undefined: pdx, pdc, CoreLibs, Catalog, `UDEFS`, `VPATH`, FNV-1a, FPU, 1-bit PNG, image-table naming. The milestones are used before they are introduced.
* **N6:** the decision codes D4, D7 and D8 don't always say they come from the brief.
* **N7:** "HUD", "score bar" and "score and lives strip" all name one element.
* **N8:** effect details are unspecified:
  * shake pattern
  * particle velocity and lifetime
  * how the trail looks
  * how a new high score is marked
  * crank prompt size
* **N9:** event positions for `LifeLost`, `BrickBroken` and `PaddleHit` are undefined.
* **N10:** `pushContext` and `popContext` are not mentioned for drawing into bitmaps, and the `loadBitmap` path format isn't given.
* **N11:** switching between `make` and `make DEBUG=1` reuses stale object files. Say "`make clean` first".
* **N12:** `level_check` with a missing row, `LEVEL_COUNT` as macro or const, and that level 1's layout is left to the implementer.
* **N13:** "ten rounds" in Goal 1 is undefined.
* **N14:** recording is not always on, and a crash loses it. State this as a known limit.
* **N15:** the coverage requirement has no way to enforce it.
* **N16:** the minimum vertical speed method isn't given, and it only matters after a multiball rotation.
* **N17:** the boost formula doesn't say whether it uses the absolute delta or keeps the sign.

## Main-session notes

* **B1 checked:** `common.mk` line 167 compiles the Simulator library with `$(SIMCOMPILER) … $(SRC)`, using the literal list. The SDK's Hello World example uses `SRC = src/main.c`, with the directory included.
* **M12 checked:** `setup.c` lines 20–22 have an unused `_REENT` parameter. `common.mk` passes `-Wno-unused`, but `UDEFS` is added later on the command line. A later `-Wextra` may turn the warning back on and, with `-Werror`, break the device build. The M0 build will show this.
* **Overlap with Stage 5:**
  * M8 / N10 here is the same as Stage 5's N10 (squash state in the core).
  * M10 overlaps Stage 5's N1 and N2 (debug modes and replay arriving late).
  * M11 and M12 are Stage 5's N5.
  * N2 here is Stage 5's N8.
  * One fix pass can address both stages.
