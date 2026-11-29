# Stage 5: Initial zoom-out review

* **Target:** [docs/designs/powerups.md](../../designs/powerups.md), the full file (lines 1–575)
* **Standard:** EGM zoom-out standard
* **Date:** 2026-11-29
* **Context given:** the files the design links to, `CONVENTIONS.md`, and the game code under `src/core/`, `src/platform/render.c`, `src/platform/fx.c`, `src/config.h` and `src/levels/level_01.c`

**Verdict:** the overall direction is sound and simple:

* one list of kinds and one switch statement
* every rule stays in the core
* the state lives in one group, with a test that each field changes the checksum
* the work comes in slices the author can play
* it reuses existing patterns: capsule slots, `render_overlay`, and `capsules_clear` as the model for clearing effects

The review found 1 Blocker, 3 Major findings and 6 Nits.

## Blocker

### 1. The explosion event doesn't say which bricks broke

**Where:** §4 (line 162), item 53 (line 445), the Stress parts of §10 (line 216) and item 50 (line 432).

Item 53 tells the effects code to flash "each of the 8 neighbours that are now empty". The effects code can't tell a brick that broke in this explosion from a cell that was already empty.

* **Normal play:** Level 1 has empty rows (0, 5 and 7) and open shafts (columns 2 and 13). So almost every explosion at the edge of the wall would flash bricks that were never there.
* **Stress:** the bricks come back in the same frame (`step_stress`, game.c lines 158–163), before the effects code runs. So no neighbour is ever "now empty", and only the centre flashes. The most expensive new drawing work is redrawing up to 9 brick cells per explosion, with dozens of explosions per frame when balls are both burning and Thru. That work never runs in Stress, so the frame-time test would pass without measuring the real cost.

This goes against the brief's rule that drawing must not have to reconstruct what happened.

**Fix:** the explosion event carries exactly which cells broke, for example a 9-bit mask of the 3×3 block set by `explode`. The effects code flashes exactly those cells. In Stress the mask is set before the bricks come back, so Stress flashes them too.

## Major

### 2. Level 1 silently cuts multiball from 6 capsule bricks to 2

**Where:** Overview (line 23), item 41 (lines 362–375).

Today Level 1 has 6 multiball bricks, at the author's request. The new layout keeps 2 and puts Fireball, Thru and Laser in the other places. The overview says the new bricks are added "next to the existing multiball bricks", but they actually replace them, and the design never says so.

Multiball is today's main source of action. Judging "does it feel more intense?" while making two changes at once (adding power-ups, removing most multiball) can't tell which change caused what. That is the same reason the design rejected building all eight power-ups at once.

**Fix:** keep all 6 multiball bricks and add the 6 new ones elsewhere (12 capsule bricks is within the limit of 16). Or state the cut as a deliberate decision with its reason.

### 3. The frame-time cuts target costs that are already measured, and miss the new ones

**Where:** §10 (lines 208–216), items 47 and 53.

* **At most 4 bursts per frame.** The particle pool is fixed at 64 and reuses its oldest slots, and Stress already keeps it nearly full. Drawing cost is bounded by the pool, not by how many bursts start, so the cap saves almost nothing.
* **Shake doesn't restart.** Shake costs one call per frame either way, and under constant brick breaking it runs constantly either way. It changes the feel, not the frame time.
* **Trails for the first 3 balls only.** Trails for 9 balls are already inside today's measured 20.8 ms.

The genuinely new costs aren't on the list:

* explosion flashes redrawing brick cells
* the screen area marked for redraw around each laser shot
* the paddle marks
* choosing a ball picture for every ball, every frame

§10 itself says "measure where the time goes before cutting anything else".

**Fix:** build M8 without the cuts, run the corrected Stress (Blocker 1), and record the longest frame. Keep the list as an ordered set of fallbacks, to use only if Stress fails. Put brick-flash redraws first, for example flashing only the centre cell under load. Drop "shake doesn't restart" unless a measurement shows it helps.

### 4. Marked Approved while version 1 is still open

**Where:** Status (line 4), the open question "Version 1 first?" (line 62), items 42, 44 and 54.

M6 (art) is still in progress. M7 and M8 rewrite the same areas M6 owns: art loading in `render.c` and `tools/make_art.py`, and they delete `capsule.png` and `ball.png`. Without a tagged version 1 there is nothing to roll back to, which goes against the design's own rollback requirement.

**Fix:** decide before approval. Either close and tag M6 first, or make it an explicit entry condition for M7.

## Nits

### 5. The event list gains fields nobody reads yet

**Where:** items 36 and 60.

* `Event.power` and `events_push_power` are used only by a printout in the Mac replay tool.
* `EVENT_LASER_FIRED` is used by nothing, since there is no audio.

**Fix:** let the replay tool read the caught kind from the game state, or reuse the payload field from Blocker 1. Add the laser event when something actually uses it.

### 6. The 3-charge cap can't be reached

**Where:** §2, items 35 and 50, and the tests in item 55.

Level 1 has 2 Fireball and 2 Thru bricks, so the paddle can never hold more than 2 charges of one kind.

**Fix:** keep the counter, but drop the 100-point rule until a level can exceed 3, or call the cap plainly a defensive limit.

### 7. `explode` risks copying `break_brick`

**Where:** item 49.

**Fix:** split `break_brick` into a silent part (scoring, counting and dropping the capsule) and the event push. `explode` and laser shots call the silent part, so the scoring rules live in one place.

### 8. Effects are cleared in more places than needed

**Where:** §7 and item 50.

A lost life and a level clear always end in a new serve or the end of the game, and a new game resets everything anyway.

**Fix:** one call in `enter_serve` is enough. If the extra calls stay, say that they copy the existing `capsules_clear` pattern.

### 9. The plan pins details better left to the code

These are the Stress formula `slot % 4 + 1`, the changed `bounce_off_paddle` signature, the 2 px mark spacing, the exact shot start positions, and the blink rule of "every other group of 5 frames".

For example, `ball_step` already has access to the whole game, so the charge hand-over can run there, after the paddle bounce, without changing `bounce_off_paddle`.

**Fix:** state the rule ("Stress capsules cycle through all four kinds", "shots start at the paddle ends") and leave coordinates and function signatures to the implementation.

### 10. Document links and layering

**Where:** "Builds on" (line 7), §11, item 64.

* D4 is defined in `docs/planning/concepts_brief.md`, not in tegel.md.
* tegel.md's "As built" notes already contradict its main text (§8 still says one capsule at a time and 3 balls). "Where they disagree, this one wins" adds a third source of truth on top.
* Item 42 leaves out `sync_bricks` (render.c line 391), which reads `drops_capsule` and must switch to `power`.

**Fix:**

* Fold the §8 "As built" facts into tegel.md's main text as part of item 64.
* Name concepts_brief.md for D4.
* Add `sync_bricks` to item 42.
