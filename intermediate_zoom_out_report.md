# Stage 8: Intermediate Zoom Out Review

* **Target:** [docs/designs/tegel.md](docs/designs/tegel.md), full file (844 lines). Unchanged since the Stage 5 re-audit.
* **Reviewer:** egm-zoom-out (fresh context), applying the Zoom Out standard.
* **Input:** the proposals in [zoom_out_report.md](zoom_out_report.md) (open N1–N10), [comprehension_report.md](comprehension_report.md) and [critic_report.md](critic_report.md).
* **Date:** 2026-11-28

## Verdict

**Approve with changes.** The design still targets the root problem: finishing a playable game, checked on the device, with code written only by Claude.

Stages 6 and 7 propose about 80 changes. About 20 are needed, and most of those are one-line fixes. Applying all of them would make the design worse:

* Stage 6's "two pages of precise rules" would turn the design doc into a second copy of the code, which drifts from the real files. Stage 5 (N9, Z13) already warned against that.
* Stage 7 read only lines 1–449. Some of its items are already answered in the implementation plan.

**Principle for the fix pass:** the design states *guarantees*. Exact rules live in the code, `config.h` and tests.

## 1. Apply

| Item | Why |
|---|---|
| **Comprehension B1:** `SRC` entries are paths from the project root (line 509) | `common.mk` line 167 passes `SRC` straight to clang. Without this fix, M0 fails |
| **Zoom-out N5 = Comprehension M11:** the grep gets `-r` and a pattern that matches calls only. Add `-Wdouble-promotion` to the test and replay builds | Otherwise the allocation gate never fails |
| **Comprehension M12:** the SDK's `setup.c` gets warnings-as-errors too. Make it an M0 check | `common.mk` line 89 adds it to `SRC` |
| **Zoom-out N1 = Critic C4:** always record in debug builds. Fast start becomes a `Settings` field the core applies | Otherwise the pass-through test can't be recorded |
| **Zoom-out N2 (device part):** one check with a *device* recording | The Simulator and the Mac use the same clang, so a match proves nothing about the device |
| **Zoom-out N3, N4, N8, N10:** <ul><li>remove editing leftovers</li><li>say exactly what is deleted when boost goes</li><li>move `squash_frames` to `fx.c`</li></ul> | Consistency and the two-layer rule |
| **Critic C8 = Comprehension B5:** one pass/fail definition. Time from one `update()` start to the next. A frame counts as dropped above about 25 ms | "Zero frames over 20 ms" either fails on timing noise or measures the wrong interval |
| **Critic C7 = Comprehension M9:** the stress scene keeps its load for 120 s. Bricks respawn, the bottom reflects, 3 balls stay at top speed, shake runs at the normal maximum rate | Otherwise Goal 3's measure means nothing |
| **Critic C13:** §10 becomes the only polish checklist | The finish line for the vaguest goal |
| **Critic C2:** one sentence on what an M1 crank no-go means | The brief asked for this to be decided in advance. **Author decision** |
| **Critic C11, C12, Comprehension N1, N3, N6:** <ul><li>"50 or 30" in Goal 3</li><li>user journey 4 wording</li><li>Paused arrow drawn from Serve too</li><li>`game_step` argument count</li><li>D codes say they come from the brief</li></ul> | Small fixes for consistency |
| **Discard the first crank change after a pause or undock** | `getCrankChange()` returns the change "since the last time this function was called" (SDK). Without this, the paddle jumps (Goal 2) |
| **Apply the vertical minimum after a multiball split. The ±20° rotation is stored as constants** | Otherwise a split ball can travel almost sideways. There is no trig in the core |
| **The level check also checks the row count** | A missing row compiles without error |

## 2. Apply in reduced form

| Item | Reduced form |
|---|---|
| **Critic C1** (Risks section) | Rename §14 to "Risks and checks to run early". Add only two risks: a freeze loses the recording, and the crank no-go |
| **Critic C3** (milestones) | A 7-line milestone list near the top, one exit check each |
| **Critic C14** (cached brick image) | One line in §14's "If it fails" column, not a full Alternatives entry |
| **Critic C15** (jargon) | One sentence: "From the Technical Plan on, this document is for Claude sessions." No glossary |
| **Critic C16** (wording) | "Expected identical; checksums detect drift". Use "author", "Claude session" and "all code" consistently |
| **Critic C5** (lost recording) | Also write `rec.dat` on `kEventTerminate` and `kEventPause`, neither of which happens during play. State that a freeze loses the recording. Don't add the lock write or a console checksum log |
| **Critic C6, Comprehension M3** (settings drift) | Read `Settings` only at game start, so menu changes apply from the next game. Store the git commit in the recording header, and have replay warn about "different code" before it blames the platform. `game_init` takes the level and settings |
| **Milestone order** (Zoom-out N2, Comprehension M10) | Only Fast start goes into M2. Overlay, frame log, stress scene and replay come in a short step right after the M2 exam, before M4 |
| **Paddle hits** (Critic C9, Comprehension B3) | Three rules: only balls moving down bounce, an overlap pushes the ball above the paddle, a side hit counts as a top hit. No swept paddle until play shows a problem |
| **State timing and inputs** (Comprehension B2, M7) | One line each: LifeLost and LevelClear last N frames (from `config.h`); where A works; docking pauses from Serve and Play |
| **Brick collision** (Comprehension B4) | State the guarantees: push out of the brick, one reversal per axis, a fixed check order. The algorithm lives in `physics.c` and its tests |
| **Speed rules** (Comprehension M4) | Speed is per game, not reset on life lost, and new balls copy it |
| **Saving and high score** (Comprehension M6) | Save on entry to GameOver or Win. Add `new_high_score` to `Game`. Show the text "New high score" |
| **Coordinates** (Comprehension M14) | One sentence: all positions are centres |
| **`formatString`** (Critic C10) | Add it to rule 2's init-only list, because it allocates. The score is drawn from a fixed buffer. Don't widen the grep to `src/platform/` |
| **"At least 100 bricks"** | Keep it as a level-design note, and remove the link from Goal 4 |
| **Stale build objects** (Comprehension N11) | One README line: `make clean` when switching between `make` and `make DEBUG=1` |
| **"Round"** (Comprehension N13) | One game, from the title screen to GameOver or Win |
| **Goals 5 and 6** | "Measured by" points to the existing M5 and M3 exams |

## 3. Reject

* **Byte-level formats and the `game_step` step order in the doc** (Comprehension M1, M2, M15). The code and its round-trip tests define them. Exact replay comes from running the *same* code.
* **Effect details, event positions, `pushContext`, the minimum-speed method and the boost formula** (Comprehension N8, N9, N10, N16, N17). These are tuning or SDK-manual details.
* **Coverage enforcement tooling** (Comprehension N15).
* **Already covered by the plan section:**
  * the automated pass-through tests (lines 641 and 701)
  * part of the paddle side-hit rule (line 210)
* **Save retry from `save.tmp`, moving "Proposed solution", formatting nits.** Speculative, or churn.

## 4. Conflicts between proposals, and how they're resolved

1. **More detail vs less detail.** Resolved: the doc states guarantees, and the code and tests hold the exact rules.
2. **Stress scene in the platform layer vs changed core rules.** Resolved: a debug `Settings.stress` flag that the core applies, like Fast start.
3. **Tools early vs a playable game early.** Resolved: only Fast start goes into M2, and the rest right after it.
4. **Two frame-time measures vs one.** Resolved: one pass/fail definition. Work time appears only on the overlay.
5. **"Level 1 needs 100 bricks" vs removing the link to tuning numbers.** Resolved: drop the link.
6. **Settings in every frame vs a boost flag that will be deleted.** Resolved: settings are read at game start.
7. **Wider grep vs init-time allocation in the platform layer.** Resolved: no wider grep.

## 5. New findings

**🟡 F1. A committed replay test breaks with every tuning change** (lines 279, 459, 804)

* Any change to `config.h` or the physics changes the game state, so old recordings stop matching.
* As a permanent test, this would block every build. Line 279 would then send the AI looking for a "platform difference" that doesn't exist.
* Fix: make the replay match a one-time exam in M5. A recording is valid only for the git commit stored in its header. Old recordings are reference material, not tests.

**🟢 F2. The test gate is enforced only by convention** (lines 55, 452, 475)

* Fix: plain `make` runs `make test` first, so the author's one command enforces the gate.

**🟢 F3. Replay exactness is reaching its cost limit** (lines 54, 210, 279, 302, 477)

* Don't add more machinery to it.
* If the device-recording check fails, accept "exact on the same platform".

**🟢 F4. Stage 7 read only half the document.**

* Check critic items against the whole document before editing, so the same rule isn't added twice.

## Bottom line

About 20 short edits close everything that matters: the Apply list, the reduced forms, F1 and F2, merged with Stage 5 N1–N10. The design stays the same size, or gets shorter.

**One item needs the author:** C2, what an M1 crank no-go means.
