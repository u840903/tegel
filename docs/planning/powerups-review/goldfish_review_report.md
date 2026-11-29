# Goldfish Annotated Review Report

**Status: resolved** (2026-11-29). The author answered E1 B (multiball cut to 2 on purpose), E2 B (split copies are plain), E3 B (start M7 without a v1 tag) and E4 B (build without cuts, measure, one pre-approved fallback), then chose "auto accept" for all 27 PROPOSE FIX items. CONTEST and DECLINE items were left unchanged.

**Target:** [docs/designs/powerups.md](../../designs/powerups.md) (full file, lines 1–575)

**Sources:**

* [Stage 5 zoom-out](zoom_out_report.md) (Z)
* [Stage 6 comprehension](comprehension_report.md) (C)
* [Stage 7 critic](critic_report.md) (K)
* [Stage 8 intermediate zoom-out](intermediate_zoom_out_report.md) (I)
* [Stage 9 implementation readiness](implementation_readiness_report.md) (R)

Findings that point at the same problem are merged into one item, with every source listed.

**Summary:**

* 4 ESCALATE, decisions only the author can make
* 27 PROPOSE FIX
* 1 CONTEST
* 6 DECLINE

---

## ESCALATE (the author decides)

### [E1] Multiball: 6 capsule bricks or 2 on Level 1 (Z Major 2, C Major 7, K M1) – Severity: High

* **Affected Scope:** Overview (line 23), item 41 (lines 362–375).
* **Discrepancy:** the layout cuts multiball from 6 bricks to 2, while the Overview says the new bricks go "next to" the multiball bricks.
* **Rationale:** multiball is today's main source of action. Changing two things at once makes "is it more intense?" impossible to read.
* ***AI Suggestion:*** ESCALATE.
* ***Justification:*** this is a gameplay choice, not a fact.
  * **Option A:** keep all 6 multiball bricks and add 2 each of `F`, `T` and `L`. That makes 12 capsule bricks, within the limit of 16.
  * **Option B:** cut multiball to 2 on purpose, and say so in the Overview.
* ***Proposed Edit:*** depends on the answer. Item 41's grid and the Overview change to match.

### [E2] Fireball with Thru, plus splitting, can clear the level fast (K M2, I point 6) – Severity: Medium

* **Affected Scope:** §3, §4, §5, Open Questions (line 64), Alternatives "Chain explosions".
* **Discrepancy:** chain explosions are rejected because they could clear the level in one go. But 9 split balls that are both burning and Thru do nearly the same, and the speed-up comes fast.
* ***AI Suggestion:*** ESCALATE.
* ***Justification:*** you asked for spectacle and explicitly wanted three burning balls. Stage 8 advises against adding a mechanism now.
* ***Proposed Edit (if you accept the risk):*** widen the open question "Thru strength" to cover Fireball with Thru and splitting, with the same fallback (a brick limit). Reword the chain-explosion rejection so the two are consistent.

### [E3] Version 1 first? (Z Major 4, K M7, every stage) – Severity: High

* **Affected Scope:** Status (line 4), Open Questions (line 62), items 42, 44 and 54.
* **Discrepancy:** marked Approved while "close and tag M6 first?" is undecided. M7 and M8 change the same art files as M6, and there is no tagged version to go back to.
* ***AI Suggestion:*** ESCALATE.
* **Option A:** close M6 first:
  1. run M6's exam (ten full games and Stress)
  2. tag v1.0
  3. M7 starts only after that, as an entry condition written into the design
* **Option B:** start M7 now and drop the version 1 tag.
* ***Proposed Edit:*** Option A adds "Entry condition: M6 closed and tagged v1.0" before M7. The open question is removed either way.

### [E4] Frame-time cuts: build them now, or measure first (Z Major 3, K M5, I point 2) – Severity: Medium

* **Affected Scope:** §10, items 47 and 53.
* **Discrepancy:** you chose to keep the three cuts:
  * 4 bursts per frame
  * shake doesn't restart while running
  * trails for 3 balls only

  Three stages argue against building them before measuring:
  * the particle pool already limits the particle cost
  * shake costs the same either way
  * trails for 9 balls are already inside the measured 20.8 ms
  * "trails for the first 3 balls" would flicker, because removing a ball moves the last ball into its slot
  * the real new cost, redrawing brick cells for explosion flashes, isn't on the list
* ***AI Suggestion:*** ESCALATE (it reverses your earlier decision).
* **Option A:** keep your decision, but drop only the trail cut, because it flickers.
* **Option B:** build M8 without cuts, run the corrected Stress, and if it fails apply one pre-approved fallback (flash only the centre brick under load), then measure again.
* ***Proposed Edit:*** depends on the answer.

---

## PROPOSE FIX

### [F1] The explosion event carries which cells broke (Z Blocker 1, C Major 4, K M3, I point 9) – High

* **Change:** in §4 and items 48, 49 and 53, `EVENT_EXPLOSION` carries a 9-bit mask of the cells that broke, set by `explode`. The effects code flashes exactly those cells. This works in Stress too, because the mask is set before the bricks come back.

### [F2] Stress runs the normal Play step (I Major A; replaces C Major 1) – High

* **Change:** §10, plus items 39, 50, 56 and 60. Stress uses the same step as play:
  * it presses A every frame while Laser is on
  * it keeps the charges and the laser time full
  * after the step, it refills bricks and capsules, and skips the lost-life and level-clear checks

  The per-milestone Stress bullets become one rule. `step_stress` stops being a copy of `step_play`.

### [F3] Where shots move, and what they hit (C Majors 2–3, I Nit C, R R3) – High

* **Change:** item 60.
  * `shots_step` lives in `src/core/physics.c`, is declared in `physics.h`, and runs straight after `step_balls` and before `catch_capsules`.
  * A new core helper finds the brick at a point and reports "no brick" outside the grid. `collide_bricks`, `shots_step` and the effects code all use it.
  * A shot outside the grid hits nothing and flies on to the top wall.

### [F4] What a capsule with no kind does (R R1) – High

* **Change:** items 36, 38, 39, 42 and 46.
  * `capsule_spawn` is never called with `POWER_NONE`.
  * `catch_capsules` and the drawing code ignore such a capsule.
  * `power` is the last field of `Capsule`.
  * The test helper `drop_capsule_on_paddle` and the two `Capsule` literals in test_game.c set `POWER_MULTIBALL`.
  * Rename `CAPSULE_CAP_POINTS` at test_game.c line 425.

### [F5] The Stress unit test checks `bricks_broken` (R R2, C Major 11) – High

* **Change:** in items 55 and 58, `test_stress_scene` asserts that `g.bricks_broken` grows by more than 100 over 6000 frames, instead of counting brick-broken events. It also asserts 9 balls throughout and that the game stays in Play. M8 then keeps the build passing.

### [F6] The exams are written for the author (R R4) – High

* **Change:** every milestone exam gets one fixed layout:
  * **Claude checks** (build, tests, Simulator)
  * **Author checks on the device**, as concrete questions taken from Goal 3, for example: "Can you see the flame on the paddle? Can you see which balls burn?"
  * **Pass**, for example: "Stress for 120 s, 0 frames over 25 ms; the longest frame is written down"

  CUJ 5 (a lost life clears everything) is checked from M8 onward.

### [F7] One pass bar for frame time (K M5, Z, style) – High

* **Change:**
  * Goal 5 is renamed "50 fps holds under Stress": pass means 0 frames over 25 ms, and the longest frame is recorded against the 20 ms target at every milestone.
  * "When frame time runs short" becomes "by fixed per-frame limits".
  * The headroom figures are corrected: the busiest frame today is 20.8 ms, which is 0.8 ms over the 20 ms target and 4.2 ms under the 25 ms limit.

### [F8] A short Risks section (K M6, I point 7) – Medium

* **Change:** a new "Risks" table with one line per risk: the risk, where it is covered, and how it is handled. It links to §10, the Open Questions and the Alternatives without repeating them. The risks:
  * frame time
  * clearing the level too fast (E2)
  * lost events, which only ever lose effects, never game state
  * recordings across milestones
  * shake running almost constantly
  * capsules you can't tell apart

### [F9] Laser lasts 10 seconds in CUJ 3 (C Major 8, K M8) – Medium

* **Change:** "for 10 seconds; during the last second the cannons blink, then disappear."

### [F10] "Wall" means only the screen edges (C Nit, K M9) – Medium

* **Change:** the bricks are called "the bricks" throughout, and "wall" is kept for screen edges (top wall, side walls).

### [F11] Define "charge" in the Overview (K M10) – Medium

* **Change:** add "Each caught Fireball or Thru capsule gives the paddle one charge (up to 3 of each); each ball that touches the paddle takes one."

### [F12] Attribute the claims (K M11) – Medium

* **Change:**
  * "players learn the whole game within a few minutes" becomes "in the author's playtesting".
  * "players most often name" becomes "in the research the author collected (Arkanoid, DX-Ball, Shatter reviews and FAQs)".
  * "cost a fraction" becomes "expected to cost a fraction".
  * "the Stress test proves" becomes "the Stress test must prove".

### [F13] Goal 7 without the tautology (K M12) – Low

* **Change:** "The author plays Level 1 on the device and judges whether it is more intense than before."

### [F14] Fix the heading levels and section rules (K M13, structure Nit 2) – Low

* **Change:** "Future Improvements" becomes a top-level section, and the horizontal rules match tegel.md's layout.

### [F15] How capsule bricks look, and `sync_bricks` (C Major 6, Z Nit 10) – Medium

* **Change:**
  * §1 and the Overview say that capsule bricks of every kind keep today's capsule-brick image (solid white), which differs from a plain grey brick.
  * Item 42 adds: "`sync_bricks` checks `power != POWER_NONE`".
  * Item 41 updates the comments in `level_01.c`.

### [F16] Paddle marks and cannons in the overlay (C Major 9, R Nit 7) – Medium

* **Change:**
  * Marks and cannons are drawn in `render_overlay`, each with its own redraw area, so they leave no trails. They show only in Serve and Play, which `render_overlay` already guarantees.
  * If the mark art is missing, they are drawn as small filled squares.

### [F17] Drop the unused event fields; name the explosion event (Z Nit 5, I points 3–4, C Major 10) – Medium

* **Change:**
  * Remove `Event.power`, `events_push_power` and `EVENT_LASER_FIRED`. The replay tool reads the caught kind from the game state.
  * M8 adds an `EVENT_EXPLOSION` case to `fx.c` and the name "Explosion" to `tools/replay.c`, which also prints the power-up state and the shots.

### [F18] Explosion bursts take a particle count (C Major 5) – Medium

* **Change:** `burst()` gains a count argument. A broken brick uses a random 6–8, as today, and an explosion uses `FX_EXPLOSION_PARTICLES`.

### [F19] Explosions and shots reuse `break_brick` (Z Nit 7) – Medium

* **Change:** `break_brick` is split into a silent part (score, count, capsule drop) and the event push. `explode` and `shots_step` call the silent part.

### [F20] Clear power-ups in one place (Z Nit 8, I point 10, R Nit 4) – Low

* **Change:** `powers_reset` is a private function in `game.c`, called in `enter_serve` and at the Stress exit. The lost-life and level-clear calls go. Nothing counts outside Play, and nothing is drawn outside Serve and Play.

### [F21] An honest checksum test (K M4, I point 5, R Nit 5) – Medium

* **Change:**
  * The helper is named `mix_powers`, after `mix_settings`.
  * The test's field list sits next to the `Powers` definition, with a comment saying to update both together.
  * The claim is reworded: the test proves every listed field is in the checksum. It does not catch a field missing from both lists.

### [F22] M7 placeholder behaviour (I Nit B, style Major 3) – Low

* **Change:** in M7, catching `F`, `T` or `L` only sends the catch event. There are no placeholder points and no test for them; the test checks only that the kind is carried through. `POWER_CAP_POINTS` is introduced in M8.

### [F23] Tell flame and arrow apart in words (R R5) – Medium

* **Change:**
  * The flame is a filled teardrop with a ragged top.
  * The arrow is a hollow chevron on a thin shaft.
  * The 3 dots and 2 bars stay as they are.

  The pixel art is left to `make_art.py` and the M7 device check.

### [F24] A rule for how much detail the plan pins (Z Nit 9, I point 1) – Low

* **Change:** one sentence at the top of the plan: "Anything that changes game state or replays is exact here; pixel art, blink timing, spacing and function signatures are left to the code and the author's device check." Remove the pixel-level pins (mark spacing, blink formula) and the `bounce_off_paddle` signature change: the hand-over runs in `ball_step` after the bounce.

### [F25] Plan housekeeping (R Nits 1–3, 6, 9–13; style Nits) – Low

* **Change:**
  * `level_load` makes every letter except `.` alive.
  * Update the outdated comments on `MAX_CAPSULES` and `REPLAY_VERSION`.
  * The trail bullet moves to the `render.c` item, if E4 keeps it.
  * M9 types: `bool thru`, `int thru_charges`.
  * M9 and M10 tests name their test files.
  * Item 63 is marked done.
  * One list of document updates.
  * Full paths everywhere, including `CONVENTIONS.md`.
  * Name the reused helpers: `table()`, `img_from()`, `round_ball()` (which stays), `art_load_table`, and the `brick_table` pattern.
  * The verification commands show `REC=` and `NAME=`.

### [F26] Fix the tegel.md references (Z Nit 10, K Nits 6–7) – Low

* **Change:**
  * Item 64 updates tegel.md §8's main text to current facts (9 balls, 16 capsule slots) instead of only adding a pointer.
  * D4 is marked as replaced in `docs/planning/concepts_brief.md`.
  * The Stress reference points to tegel.md §12, "Debug tools".

### [F27] State the bigger catch area (K Nit 1) – Low

* **Change:** §9 notes that the 16×8 capsule is also easier to catch, multiball included.

### [F28] Recordings across milestones (K Nit 4, I point 8) – Low

* **Change:** one sentence: "A recording replays only on the build that made it (the replay tool reports a commit mismatch); the reference recording is re-made at each milestone."

### [F29] Add the missing alternatives (K Nit 3) – Low

* **Change:** short entries for:
  * Fireball with 4 neighbours instead of 8 (rejected: a smaller blast reads less as an explosion)
  * catching the same kind again: reset, extend or points (rejected in favour of a stacking charge, because the charges are visible)
  * Laser limited by shots instead of time (rejected: a shot count needs a display, and there are no visible counters)

### [F30] Wording pass (style Nits from stages 7 and 9) – Low

* **Change:** apply the wording nits:
  * "which now looks burning"
  * "up to 8 bricks"
  * one tone throughout
  * "an error message"
  * "matching the existing ball and capsule art"
  * "which removes the game"
  * "after the damage is done"
  * "players read them instantly"
  * "most Playdate-specific"
  * "needs relief"
  * "This is wanted"
  * "about half"
  * "dozens of bricks", with an upper limit
  * the redundant Thru sentence
  * the Laser-on-B pros and cons
  * CUJ 2's downward breaks
  * one name per power-up, with code names in code format
  * "renamed" becomes "replaced"
  * "clear clear"
  * `LASER_FRAMES`

---

## CONTEST

### [X1] "Paddle marks must be stated to show only in Serve and Play" (I point 10) – Low

* ***AI Suggestion:*** CONTEST.
* ***Justification:*** `render_overlay` already returns early while a message box or full-screen art is up (`src/platform/render.c`, lines 442–443, `state_has_screen`). Stage 9's codebase reviewer confirmed this. Saying the marks are drawn in `render_overlay` (F16) covers it.

## DECLINE (recorded, not fixed)

* **A compile-time size check** (K M4). Replaced by F21: it breaks on harmless layout changes.
* **A replay version bump per milestone** (K Nit 4). Replaced by F28.
* **Pixel maps, the blink formula, the `capsule_step` element type, whether `explode` is public** (C Nits). Left to the code under F24.
* **The 3-charge cap can't be reached on Level 1** (Z Nit 6). Kept as a defensive limit; F11 explains it.
* **Shake cooldown and Reduce Flashing for explosion flashes** (K Nit 2). Explosions use the existing shake, which already respects Reduce Flashing. Brick flashes are cell flashes, not screen flashes, as today. Revisit only after playing.
* **A separate Risks H2 restating every risk** (structure Major 1). F8's table covers it without repeating anything.
