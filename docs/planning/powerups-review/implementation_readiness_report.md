# Stage 9: Implementation readiness test

* **Target:** [docs/designs/powerups.md](../../designs/powerups.md), DetailedRange (lines 319–575)
* **Reviewers:**
  * implementation readiness (implementation-readiness standard)
  * codebase details (implementation-readiness standard)
  * style
* **Date:** 2026-11-29

**Verdict:** not ready to implement as written. There are no Blockers. This stage found 5 new Majors after removing duplicates, and its findings are new: gaps the earlier stages already reported are not repeated here.

**What is ready:**

* **Phasing:** four milestones, each ending with a build and an exam by the author.
* **Constants:** exact names and values in `config.h`.
* **Level 1 grid:** checked; 16 columns, 70 bricks, 2 capsule bricks of each kind.
* **Exact rules for game state:** the hand-over order, the laser countdown order, where shots start, and the order in which an explosion breaks bricks.
* **Verification commands:** they match real Makefile targets.
* **The plan's claims about existing code:** every file, function, field and constant it names exists in the shape it describes.

## Major

### R1. A capsule with no kind has no rule, and existing tests will create them *(readiness, codebase)*

After M7, a capsule built without a kind has kind 0 (`POWER_NONE`). The plan never says what catching or drawing one does. The drawing code would look up image −1.

Existing tests build capsules without a kind:

* `drop_capsule_on_paddle` (test_game.c lines 390–395)
* two `Capsule` literals (lines 465 and 482)

Whether the multiball tests still pass therefore depends on an undecided rule.

**Fix:**

* `capsule_spawn` is never called with `POWER_NONE`.
* `catch_capsules` and the drawing code ignore it: no effect, nothing drawn.
* The three test sites set `power = POWER_MULTIBALL`.
* Say where `power` sits in the `Capsule` struct, because the positional test literals depend on field order.
* Rename `CAPSULE_CAP_POINTS` in test_game.c line 425 as well.

### R2. M8 breaks the existing Stress test, so `make` fails at the M8 checkpoint *(readiness, codebase)*

`test_stress_scene` (test_replay.c lines 200–223) counts brick-broken events and requires more than 100. From M8, every Stress ball burns, and an explosion sends one explosion event and no brick-broken events. The count stays near 0 and the test fails. M9 changes this again.

**Fix:** item 55 changes the check to "`bricks_broken` grows by more than 100", which works for every power-up. Item 58 confirms it for M9.

### R3. Where `shots_step` lives isn't stated, and the helpers it needs are private *(readiness, codebase)*

`break_brick`, `floor_to_int` and `clampi` are private to `physics.c`. If `shots_step` were placed in `game.c`, it couldn't reach them.

**Fix:** `shots_step` goes in `physics.c` and is declared in `physics.h`. Add `physics.h` to item 60. `powers_reset` is a private function in `game.c`.

### R4. The milestone exams are written for the builder, not for the author who runs them *(style)*

* Each exam has a different layout: M7 says "Claude checks / Author checks", M8 only "Author checks", and M9 and M10 are bare fragments.
* "Play Level 1 with Fireball" doesn't say what to judge. Goal 3's checks never appear in any exam: you can see which balls burn, when the paddle carries a charge, and when Laser is about to end.
* "0 dropped" isn't explained near the exams. Its definition is about 200 lines earlier.
* The longest frame is recorded only in M8.
* CUJ 5 (a lost life clears everything) is first checked in M10, although clearing exists from M8.

**Fix:** one fixed exam layout in full sentences, with three parts: what Claude checks, what the author checks, and what counts as a pass. Define "dropped" each time.

### R5. The flame and arrow symbols are described almost the same way *(style)*

The flame is "a small upward triangle on a stem", and the arrow is "an upward arrow", which is also an upward triangle on a stem. The M7 exam asks whether the capsules can be told apart, but the text can't tell two of them apart.

**Fix:** name the visible difference. For example, the flame is a filled teardrop with a jagged top, while the arrow is a hollow chevron on a thin shaft. The pixel art itself is left to `make_art.py` and the device check.

## Nits

1. **`level_load` must make `F`, `T` and `L` bricks alive.** Today only `#` and `*` are alive (level.c line 49). Say "every letter except `.` is alive". *(codebase)*
2. **Outdated comments to update:**
   * `MAX_CAPSULES` in config.h ("'*' bricks")
   * `REPLAY_VERSION` in replay_format.h

   *(codebase)*
3. **The trail rule is under the wrong file.** It changes `render_overlay` in `render.c` and belongs in item 52, not item 53. Item 53 lists `fx.h` with no change. *(codebase, readiness, style)*
4. **Does leaving Stress also clear power-ups?** `capsules_clear` has a fourth call site, the Stress exit. *(codebase)*
5. **Name the new checksum helper `mix_powers`,** after the existing `mix_settings`. *(codebase)*
6. **Reuse what exists:**
   * in `make_art.py`: name `table()` and `img_from()`, keep `round_ball()` (the end screens use it), and add the new `make_power_marks` to `main()`
   * in `render.c`: name `art_load_table` and the existing `brick_table` pattern as the model
   * the placeholder capsule already sizes itself from `CAPSULE_W` and `CAPSULE_H`

   *(codebase, readiness)*
7. **Correction to Stage 8 point 10:** `render_overlay` already draws nothing while a message box or full-screen art is up. Saying the marks and cannons are drawn there is enough, and item 61 should say the same. *(codebase)*
8. **"During M7 only" (line 332) is wrong.** Thru gives placeholder points until M9 and Laser until M10. Better: "until the milestone that adds that kind's effect". *(style)*
9. **M9 and M10 tests don't name their test files, and M9's new fields have no types.** They should be `bool thru` and `int thru_charges`. *(readiness, style)*
10. **Item 63 is out of date.** The design already exists at `docs/designs/powerups.md`. *(readiness, style)*
11. **Mixed notation:**
    * some function signatures give types and some don't
    * items 56 and 60 list file names without `src/core/`
    * "renamed field" should be "replaced"
    * a repeated "clear clear"
    * "restarts it at 500" should name `LASER_FRAMES`
    * CONVENTIONS rules are cited without the file path

    *(style)*
12. **The lists of document updates don't match:** §11, line 321 and items 64–65 each say something different. Use one list. *(style)*
13. **The verification commands** could show their required arguments: `make replay REC=…` and `make fetch-rec NAME=…`. *(readiness)*
