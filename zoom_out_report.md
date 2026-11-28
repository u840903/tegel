# Stage 5: Initial Zoom Out Review

* **Target:** [docs/designs/tegel.md](docs/designs/tegel.md) (full file, lines 1–817)
* **Reviewer:** egm-zoom-out (fresh context), applying the Zoom Out standard
* **Context read:**
  * the design doc
  * `concepts_brief.md`
  * the SDK 3.1.2 C headers
  * `buildsupport/common.mk`
  * the Hello World Makefile
  * *Inside Playdate with C*
* **Date:** 2026-11-28

## Verdict

**Approve with changes.**

What the design gets right:

* It targets the real problem: finishing a playable game, judging feel on the device, and keeping AI sessions consistent.
* It avoids most speculative work: no power-up framework, no audio, compiled levels, Make instead of CMake, fixed steps.
* The milestone order holds up.

The weak spots are the **debugging and verification tools**. They matter more than usual, because nobody reads the code:

* the replay loop does not reach the AI
* replay is not exact
* the "top speed" test can't be reached in play
* the allocation counter measures nothing

## Findings

Line numbers refer to `docs/designs/tegel.md`. Spot-checks against the SDK by the main session are noted where relevant.

### 🟡 Major

**Z1. The replay loop never reaches the AI** (lines 36, 54, 276, 489, 749–764)

The problem:

* Problem 3 names "a bug no AI session can reproduce" as the likely reason the project stops. Replay is the answer the design gives.
* But replay only runs inside the game (Debug → Replay in the Simulator or on the device). An AI session can't watch the Simulator.
* The doc never says how `rec.dat` gets off the device.
* The README steps stop at "tell Claude".

Recommendation:

* Add a Mac-side replay: `make replay REC=path/to/rec.dat`. The core is pure C and already builds for tests. The replay runs `game_step` over the recording and prints the event log and a state dump at the end, or at frame N.
* Add the steps for copying the recording off the device to the README: Data Disk mode, or the Simulator's data folder.
* The in-game Replay choice then becomes optional, which frees one value on the Debug menu.

**Z2. "Exact replay" is not exact as specified** (lines 54, 276, 763, 777)

The problems:

* The recording stores crank change × 100 as `int16`. The live game used the full float, so a replay runs a slightly different game.
* Settings (sensitivity, boost) are passed into `game_step`, but the recording doesn't store them.
* Replaying a device recording on the Mac (needed for Z1) can give different float results:
  * The device compiler fuses multiply-adds by default.
  * The device and the Mac use different trig libraries.
  * The test on line 777 runs on one platform only, so it can't catch this.

Recommendation:

* `input_read` rounds the crank change to 0.01° before the core sees it, so live play and replay get identical input.
* Store Settings in the recording header.
* Compile all builds with `-ffp-contract=off`.
* Keep trig out of the core: a small table of bounce directions is enough.
* Write a state checksum every N frames, so a drifting replay reports itself.
* Or limit the claim to "exact on the same platform".

**Z3. Top ball speed is never reached in play** (lines 42–45, 189, 692)

The problem:

* Speed starts at 2.5 and rises 0.05 every 10 bricks. With at most 128 bricks, the most it can reach is about 3.1 px/frame.
* The 5.0 cap is never reached in the only level.
* Goal 4 and the M2 exam ("5 minutes at top speed") can't be carried out as written. The only way to reach top speed is the Stress scene, which is a different test.

Recommendation: pick one.

* Make the ramp reach a meaningful top speed within one level, for example 0.25 every 10 bricks.
* Or lower the cap to what can be reached, and add a debug way to start play at top speed for the M2 test.

Then state in Goal 4 which speed is actually tested.

**Z4. The allocation counter measures almost nothing** (lines 57, 168, 609–613, 780)

The problem:

* `mem.c` only counts calls to its own wrapper, and nothing would call it during play anyway.
* The allocations that could really happen during play are inside the SDK: sprites, bitmaps, text drawing, file handles. They never pass through the wrapper.
* The C API has no heap statistics. *Main session check:* `pd_api_sys.h` exposes only `realloc`.
* So "the counter stays at 0" always passes and proves nothing.

Recommendation:

* Declare the core arrays as static globals. They need no allocation at all.
* Drop `mem.c` and the counter.
* Keep the rule as a convention, checked by searching for `newSprite`, `newBitmap`, `load*` and `realloc` outside the init functions.
* Restate Goal 10's measure as "the M5 stress run shows no frame-time spikes".

### 🟢 Nit

**Z5. The level check runs in two places** (lines 49, 122, 242, 648, 681)

* `make test` already checks every level, and it must pass before every build.
* The debug start-up check, with its on-screen error, repeats it for a game with one level.
* Recommendation: keep only the Mac test. Update Goal 8 and user journey 5 to say "caught by `make test`".

**Z6. Events that nothing uses** (lines 247–249, 556)

* Ten event types plus `brick_type`, but version 1's effects only use brick broken, paddle hit and life lost.
* Recommendation: emit only the events `fx.c` uses, and add the rest when sound arrives.

**Z7. The save path breaks its own power-cut promise** (lines 266, 709)

* `save_write` deletes `save.dat` before renaming `save.tmp` onto it. A power cut between the two steps leaves only `save.tmp`, which `save_read` never looks at, so the old score is lost.
* *Main session check:* *Inside Playdate with C* says `rename` "will overwrite the file at" the target. The delete is not needed.
* Recommendation: drop the delete and rename straight over `save.dat`.

**Z8. Saving on terminate and low power is redundant** (lines 267, 522, 710)

* A new best score is saved immediately at GameOver or Win, and a game in progress never holds an unsaved best.
* Recommendation: drop `save_write_if_dirty` and the dirty flag.

**Z9. "Crank boost" uses up a scarce menu slot** (lines 89, 200, 604)

* Boost exists only to settle an M1 question, but it takes one of the three menu slots permanently.
* Recommendation: make it debug-only, or a `config.h` switch. Remove it once M1 decides.

**Z10. `paddle_vx` contradicts itself** (lines 201, 225)

* §5 says `paddle_vx` stays at 0 in version 1. §7 says the launch angle comes from paddle movement.
* Recommendation: pick one. The simplest is a straight-up launch and no `paddle_vx` in version 1.

**Z11. Build facts are slightly wrong** (lines 286, 499)

* The SDK-path fallback comes from the example Makefile, not from `common.mk`.
* *Main session check:* `common.mk` line 17 sets `CLANGFLAGS = -g` with a plain `=`. A `CLANGFLAGS +=` placed above the `include` is silently overwritten, which drops `-Werror` from the Simulator build.
* Recommendation: add the flags after the `include` line, and credit the fallback to the copied example Makefile.

**Z12. Sprite count is understated** (lines 177, 592, 731)

* The slot table leaves out the trail sprites (3 per ball), the overlay sprite and the state-screen sprite. The real total is about 215.
* Recommendation: list the full count in §3, so the frame-time risk check covers the real number.

**Z13. The same numbers live in two places** (§4 lines 181–191, §5, §8, and `config.h`)

* The starting values are in both the design doc and `config.h`. They'll drift apart after the first tuning, and AI sessions read the design doc.
* Recommendation: keep only the numbers that shape the architecture (sub-step versus sizes, the 20 ms budget, pool sizes). Mark the rest "see config.h", or state that `config.h` wins.

## Main-session notes

* The reviewer's two SDK claims (Z7 `rename` overwrite, Z11 `CLANGFLAGS =`) were checked against the installed SDK and hold.
* Z1 and Z2 are linked. Mac-side replay is what makes cross-platform float differences matter, so they should be fixed together.
* Z4 overlaps with Goal 10, which the author approved. Changing its measure changes an approved goal and needs the author's agreement.

---

## Re-audit (Stage 5, run 2 of 2)

The author asked Claude to apply all 13 fixes, with the faster speed ramp for Z3. A fresh zoom-out reviewer then re-read the edited document (845 lines).

**Verdict: approve with changes.** The edits removed more than they added: the allocation wrapper, in-game replay, the duplicate level check, unused events and extra save paths are gone.

### Status of earlier findings

| ID | Status | Note |
|---|---|---|
| Z1 | Resolved | `make replay` and the README copy steps exist. The Simulator data path (line 500) is checked in the M0 exam. |
| Z2 | Partially resolved | Rounding, settings in the header, `-ffp-contract=off`, no trig and checksums are all in. The device-versus-Mac claim is never tested (N2). The multiball ±20° rotation also needs constants. |
| Z3 | Resolved | Speed +0.25 per 10 bricks, plus Fast start. See N7. |
| Z4 | Resolved | `mem.c` removed and Goal 10 restated. The grep check has a bug (N5). |
| Z5 | Resolved | |
| Z6 | Resolved | |
| Z7 | Resolved | `rename` overwrite confirmed in *Inside Playdate with C*. |
| Z8 | Resolved | |
| Z9 | Resolved | Leftovers remain (N4). |
| Z10 | Resolved | |
| Z11 | Resolved | The reviewer confirmed the late `CLANGFLAGS +=` takes effect. |
| Z12 | Resolved | 209 sprites. |
| Z13 | Resolved | `config.h` wins. |

### New issues introduced by the edits

**🟡 N1. Debug modes exclude each other, and two of them change game state outside `game_step`** (lines 273, 277, 281, 766–768, 776)

* "Debug" is one options item, so Record can't be combined with Fast start or Overlay. The top-speed pass-through test can't be recorded.
* Fast start and Stress write into core state from `debug.c`, and neither is stored in the recording header. Even if recording were allowed at the same time, the replay would start from different state.
* Fix:
  * Always record in debug builds, and drop "Record" from the menu.
  * Make Fast start a `Settings` field that the core applies, and store it in the header.
  * Stress stays a platform-only scene that is never recorded.

**🟡 N2. Replay arrives too late, and the cross-platform claim is never tested** (lines 295–302, 771–790, 804)

* §14 lists "replay matches every checksum" as an M0/M1 check, but replay is built in M5. Collision bugs will show up in M2.
* Both checks use a *Simulator* recording. The Simulator and the Mac replay tool are built by the same Mac clang, so a match proves nothing about the device (gcc) versus the Mac (clang).
* Fix:
  * Build the recording, checksum and `tools/replay` in M2.
  * Check them with a *device* recording.
  * Move the §14 row to the milestone where replay exists.

**🟢 Nits**

* **N3:** the §14 fallback "replay in the Simulator" points to a removed feature. Use "exact on the same platform only; report the first mismatching frame".
* **N4:** Crank boost lingers after "removed after M1": in `Settings`, a parameter, a test, a `config.h` constant, the header flag and rule 11. Say exactly what gets deleted.
* **N5:** the grep check has no `-r`, so it exits with status 2 and never fails. It also matches comments. The test and replay flags leave out `-Wdouble-promotion`. Use `grep -rnE '\b(malloc|calloc|realloc|free|sinf|cosf|atan2f)\s*\('`, and add the trig names to enforce rule 12.
* **N6:** `rec.dat` is lost when quitting through the system menu, and the "end the game" step fails for a stuck-state bug. Also write on `kEventTerminate`, and have the README add "or switch Debug off".
* **N7:** "Level 1 has at least 100 bricks" ties the level to tuning numbers. Drop it, since Fast start covers the test, or assert it in `make test`.
* **N8:** editing leftovers:
  * the "#### 15. (removed)" placeholder and the "30a" numbering
  * user journey 4 still refers to the open docked-crank question
  * the life-lost flash is "once" in one place and "2 frames" in another
* **N9:** the edits added low-level detail (the `roundf` formula, byte layout, full command lines) that will drift from the real files. State what each piece must guarantee instead.
* **N10:** `Paddle.squash_frames` is visual state kept in the core, and it would be part of the checksum. Move it to `fx.c`, driven by `PaddleHit`.
