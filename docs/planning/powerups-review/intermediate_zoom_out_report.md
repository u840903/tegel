# Stage 8: Intermediate zoom-out review

* **Target:** [docs/designs/powerups.md](../../designs/powerups.md), the full file (lines 1–575)
* **Standard:** EGM zoom-out standard
* **Date:** 2026-11-29
* **Input:** the Stage 5, 6 and 7 reports. The design has not changed since those reports.

**Verdict:** the earlier reports cover the main problems. This stage adds 3 findings, and simplifies or rejects 10 earlier proposed fixes that would add complexity or conflict with each other.

## New findings

### Major A. Stress copies the game step, and the plan makes the copy grow at every milestone

**Where:** items 50, 56 and 60, and §10. In the code, `step_stress` (game.c lines 146–168) is a second copy of `step_play` (lines 170–196).

Each milestone adds a Stress-only path next to the real one:

* flags forced on every frame instead of the charge hand-over
* automatic firing instead of the A-press path
* a separate place for moving shots and the countdown

Stage 6's fix (a 6-step call order for `step_stress`) keeps the copy and makes it longer.

Stress is the pass bar for 50 fps. If it runs different code than real play, it measures a different game. The hand-over, the A-press firing and the speed update would never run under Stress, and every later power-up would need adding twice.

**Fix:** Stress runs the normal Play step, with three differences:

1. It feeds the normal input, for example "A pressed" every frame while Laser is on.
2. It keeps charges and laser time full.
3. After the step, it refills bricks and capsules and skips the lost-life and level-clear checks.

The design then needs one sentence instead of a new Stress bullet in every milestone. This replaces Stage 6 Major 1.

### Nit B. Keep M7's placeholder behaviour out of the tests

M7 gives `F`, `T` and `L` catches placeholder points, plus a test for them, and M8–M10 delete both.

**Fix:** in M7 these catches push the event and do nothing else. Test only that the kind is carried through.

### Nit C. The brick-cell lookup would be the third copy

* The core finds a brick from a position in `collide_bricks` (rounding down).
* The effects code has its own `brick_cell`, which rounds toward zero instead.
* Laser shots would add a third version. Stage 6 Major 3's edge bug comes from exactly this.

**Fix:** one core helper that finds the brick at a point, or reports "no brick" outside the grid, used by all three. Stage 6 Major 3 then becomes one rule: a shot outside the grid hits nothing.

## Earlier fixes this stage disagrees with or simplifies

1. **How much detail (Stage 5 Nit 9 against Stage 6).** Stage 5 removes detail; Stage 6 asks for more. One rule settles it:
   * **Exact in the design:** anything that changes game state or replays (when shots move, what a shot hits, the order of the hand-over).
   * **Left to the code and the author's device check:** pixel art, blink timing, mark spacing, function signatures, and whether a function is public.

   So reject Stage 6's nits on pixel maps, the blink formula, the element type, and whether `explode` is public. Keep Stage 6 Majors 2 and 3, with 3 simplified by Nit C.

2. **Frame-time fallbacks (Stage 7 M5 against Stage 5 Major 3).** These conflict. Take Stage 5's approach:
   1. Build M8 without the cuts.
   2. Run the corrected Stress test.
   3. If it fails, apply one pre-approved fallback (flash only the centre brick under load), then measure again.

   Dropping the 4-bursts-per-frame cap also removes half of Stage 6 Major 5. Drop "trails for the first 3 balls" as well: balls are removed by moving the last ball into the gap, so which balls have trails would jump around mid-play and cause visible flicker.

   **Note:** the author explicitly chose to keep these cuts when the design was finalized. This point needs the author's decision.

3. **`EVENT_LASER_FIRED`:** don't add it. Nothing uses it (no audio, no visual). `EVENT_EXPLOSION` still needs a name in the replay tool in M8.
4. **`Event.power` and `events_push_power`:** drop them. They exist only for a printout in the Mac replay tool, and they go against the brief's rule that drawing reads the game state, not events.
5. **The checksum test (Stage 7 M4):** a compile-time size check breaks on harmless layout changes. Keep the per-field test, put its list next to the `Powers` definition, and reword the claim honestly. At most, add one size check on `Powers` alone.
6. **Fireball with Thru wiping the level (Stage 7 M2):** don't add a mechanism now. The author explicitly wants three burning balls. Widen the existing open question on Thru strength to cover Fireball with Thru and splitting, with the same fallback (a brick limit).
7. **The Risks section (Stage 7 M6):** if added, make it a short table of risk, pointer and mitigation, linking to §10, Open Questions and Alternatives without restating them.
8. **A replay version bump per milestone (Stage 7 Nit 4):** not needed. One sentence is enough: "a recording replays only on the build that made it; the reference recording is re-made at each milestone."
9. **The explosion mask (Stage 5, 6 and 7):** agreed. It is the simplest correct fix.
10. **One clean-up call in `enter_serve` (Stage 5 Nit 8):** agreed. The design must then say that paddle marks and cannons are drawn only in Serve and Play, or leftover charges would show on the game-over screen.
