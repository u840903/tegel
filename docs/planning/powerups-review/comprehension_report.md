# Stage 6: Comprehension test

* **Target:** [docs/designs/powerups.md](../../designs/powerups.md). FeatureRange is lines 1–318 and DetailedRange is lines 319–575.
* **Standard:** EGM re-implementation standard. Could a newcomer build the same thing from the document alone, without guessing?
* **Date:** 2026-11-29

**Verdict:** the document mostly holds together. Most terms are defined where they first appear ("trip", "charge", "slot order"), and the Level 1 grid checks out: 16 columns, 70 bricks, 8 capsule bricks. There are no Blockers.

Several things that affect replays are left to the builder's judgement, though. A few statements also contradict each other or the code. These are the 11 Majors below.

## Major

### 1. Laser in Stress: firing, counting down and moving shots are never placed (item 60, §10)

Item 60 puts the A-press check and the laser countdown in `step_play`. But in Stress, `step_play` hands over to `step_stress` before any of that runs. The document never says where `shots_step` and Stress's automatic firing go in `step_stress`.

Built literally, Stress shots never fire or never move, and Stress is the pass bar for M10.

**Fix:** list the exact call order inside `step_stress`:

1. fire the automatic pair
2. keep `laser_frames` full
3. move the balls
4. run `shots_step`
5. catch capsules
6. refill the bricks

### 2. Where `shots_step` runs in `step_play` is not exact (item 60)

"After the balls move" fits several places. The choice decides two things:

* whether a shot that breaks the last brick clears the level on that frame or the next
* whether its brick counts toward this frame's speed

Both are game state, so replays depend on it.

**Fix:** "immediately after `step_balls`, before `catch_capsules`".

### 3. Shots outside the brick grid have no defined result (item 60)

Shots start at paddle x ± 22, so as far out as x = 2 or x = 398. The brick grid spans only x = 8 to 392.

* "The brick cell under its top end" can give column −1 or 16.
* A plain integer cast rounds toward zero, so x = 2 would wrongly hit column 0.

**Fix:**

* Compute the column with floor, as `collide_bricks` does.
* A shot outside the grid hits nothing and flies on to the top wall.
* State whether "passes `WALL_TOP`" means `<` or `<=`.

### 4. The explosion flash rule can't work (item 53)

The effects code sees the grid only after the game step, so it can't tell a cell the explosion just emptied from one that was already empty. In Stress, the bricks come back before the effects run, so the 9-cell flash is never drawn. That means Stress under-measures the very cost it exists to prove.

**Fix:** the explosion event carries the set of cells that broke (a 9-bit mask).

This is the same finding as Blocker 1 in Stage 5.

### 5. The burst limit doesn't say whether Stress's particle refill counts (item 53, §10)

* Stress refills the particle pool with bursts before events are handled. If those refill bursts count toward the 4-burst limit, Stress never shows explosion bursts. If they don't count, the limit isn't the worst case.
* The document also doesn't say how an explosion gets exactly 12 particles. Today's burst picks a random 6–8.

**Fix:**

* Only bursts started by events count.
* The burst function takes a particle count, or a separate explosion burst exists.

### 6. How capsule bricks look contradicts itself and the code (Overview, §1, item 42)

* The Overview says an unbroken capsule brick "shows only that it holds something". §1 says every capsule brick is "solid white", which also describes a plain brick.
* Item 42 misses `sync_bricks` in `render.c`, which reads `drops_capsule` and won't compile once that field becomes `power`.

**Fix:**

* State that capsule bricks of every kind keep the existing capsule-brick image.
* Add the `sync_bricks` change to item 42.
* Add the outdated comments in `level_01.c` ("6 capsule bricks", "on top means multiball") to item 41.

### 7. Multiball drops from 6 bricks to 2 without the Overview saying so (Overview vs item 41)

The Overview says the new bricks go "next to the existing multiball bricks". The layout actually turns 4 of the 6 into Fireball, Thru and Laser.

**Fix:** state the change in the Overview.

This is the same finding as Major 2 in Stage 5.

### 8. How long Laser lasts differs between CUJ 3 and the plan

* CUJ 3 says: "after 10 seconds the cannons blink for one second", which makes 11 s in total.
* The plan says 500 frames in total, blinking during the last 50, which makes 10 s.

**Fix:** "for 10 seconds; during the last second the cannons blink, then disappear".

### 9. Where the paddle marks are erased is wrong (items 52 and 61)

The marks "are covered by the paddle area's dirty rect", but no such area exists. The paddle sprite covers only its own image, and the marks sit 2 px above it. Without their own area marked for redraw, the marks leave trails when the paddle moves.

The cannons have the same gap, plus three unanswered questions:

* are they drawn in the overlay or baked into the paddle?
* what does "on its top edge" mean in pixels?
* do they follow the squash frames?

**Fix:**

* Marks and cannons are drawn in `render_overlay`, with their own redraw areas and an exact y position.
* Give a fallback for missing mark art.

### 10. The new events have no handling in the plan (items 48, 53, 60, and §8)

* `EVENT_LASER_FIRED` is added, but no platform item says what it does. The effects code handles every event type, and with warnings treated as errors, the build fails without a case for it.
* §8 says the replay tool names the new events, but only M7 touches the replay tool. M8 and M10 never add names for Explosion and LaserFired, or print the powers and shots.
* The position "at the paddle" isn't defined.

**Fix:** add effects-code and replay-tool items to M8 and M10.

### 11. The Stress unit test has no pass condition (item 55)

"Stress runs 6000 frames with every ball burning" doesn't say what is checked.

**Fix:** state the assertion: no crash, 9 balls throughout, no lost events, or whatever is intended.

## Nits

* **"Wall" has two meanings.** It means the brick formation, but also the screen edges ("top wall"). Define "the wall" once.
* **Terms used without explanation.** These are used but never explained or linked:
  * Stress
  * the milestones M1 and M6
  * Simulator, and Playdate itself
  * Reduce Flashing
  * "dirty rect"
  * "the cached brick layer"
  * `CLAUDE.md`
  * `design_draft.md`
* **Item 64 points to "§12 Stress".** §12 in tegel.md is "Debug tools", and Stress is a bullet inside it.
* **Checksum details.** Say whether inactive shots' positions are hashed (inactive capsules' positions are skipped today). The checksum field test must also set `active` when it changes a shot's position.
* **The `capsule_step` array** needs its element type.
* **`explode`.** Say whether it is public, so `test_physics.c` can call it, or private.
* **Laser blink rule.** "Every other group of 5 frames" doesn't say which phase is visible. Give the formula.
* **Ball art needs pixel maps.** "A 1-pixel ring gap and 4 flame pixels" can't be drawn without guessing. Say whether the plain-ball fallback is accepted when the art is missing.
* **Shots and other objects.** State that shots pass through balls and falling capsules.
* **"Top row" means brick row 1,** because row 0 is empty.
* **Event overflow is still possible.** Even with one event per explosion, 9 balls with Fireball and Thru can exceed 96 events. Say that a lost event loses only an effect, never game state.
* **Status says Approved while an open question is still undecided.** Resolve the question, or say it doesn't block.
