# Stage 7: Critic review

* **Target:** [docs/designs/powerups.md](../../designs/powerups.md), FeatureRange (lines 1–318)
* **Reviewers:**
  * design critic (feature-spec standard)
  * structure (feature-spec standard)
  * style
* **Date:** 2026-11-29

**Verdict:** needs revision. There are no Blockers, 13 Majors after removing duplicates, and many Nits. The design's claims about the code are mostly accurate:

* the 96-event list
* the 20.8 ms busiest frame
* the order in which balls are removed
* the A button being unused in Play
* the limit of 16 capsule bricks

The Majors are internal contradictions, guarantees the design cannot deliver, and a missing risks section.

Findings marked **(also Stage 5/6)** were found independently by earlier stages.

## Major

### M1. Level 1 loses two-thirds of its multiball bricks, and the text says the opposite *(design; also Stage 5 and 6)*

Line 23 says the new kinds go "next to the existing multiball bricks". The layout actually cuts multiball from 6 bricks to 2. Fewer multiballs means fewer balls on screen, which works against Goal 7 ("more intense").

**Fix:** keep all 6 and add the new 6 beside them (12 capsule bricks, within the limit of 16). Or state the cut and its reason.

### M2. The design rejects one level-wiping mechanic and accepts another *(design)*

Chain explosions are rejected because one Fireball "could end the level in one hit". The accepted rules allow the same thing:

* A burning Thru ball can split twice into 9 burning Thru balls.
* Split copies keep their effects, and the 3-charge cap doesn't limit splits.
* Each such ball cuts a 3-brick-wide tunnel both ways on every trip, which wipes a 70-brick level about as fast as chains would.
* Every broken brick also speeds the ball up, so it reaches top speed within one or two tunnels.

The open question on Thru only covers Thru alone.

**Fix:** either accept this as intended and say so, or name a fallback for the combination. Examples: split copies don't inherit effects, or a brick limit applies when both effects are active.

### M3. One explosion event can't say which bricks broke *(design; also Stage 5 Blocker and Stage 6)*

The screen can only guess from which cells are empty now. Next to the empty rows and the shafts, it would flash bricks that never existed. In Stress, the bricks come back before the flash is drawn.

**Fix:** a 9-bit mask of the broken cells in the event.

### M4. The checksum test can't catch the forgotten field it promises to catch *(design)*

The test's list of fields is written by hand, like the checksum itself. A field missing from both still passes. Replays are the main debugging tool, so this guarantee matters.

**Fix:** a mechanical tie, such as a compile-time size check on the power-up structures next to the test. Adding a field then breaks the build until the test is updated. Or reword the claim.

### M5. The frame-time numbers contradict each other, and the pass bar doesn't prove "50 fps holds" *(design, style, structure)*

* Goal 5 is titled "50 fps holds", but the test passes any frame up to 25 ms. A steady 24 ms frame is about 42 fps.
* "Less than 1 ms of headroom" (line 238) is wrong both ways: against 20 ms there is no headroom (20.8 ms is over), and against 25 ms there are 4.2 ms.
* Goal 5 says "when frame time runs short, effects give way". That implies measuring time, which the design itself rejects in favour of fixed counts.
* If Stress fails, the only plan is "measure". There is no fallback the author can approve in advance.

**Fix:**

* State one pass bar and one target.
* Record the longest frame against 20 ms at every milestone.
* Reword Goal 5 to "fixed per-frame limits".
* List further fallbacks in priority order. The likely new cost, redrawing up to 9 brick cells per explosion, goes first.

### M6. There is no Risks & Mitigations section *(design, structure)*

The standard requires one, and tegel.md has one (§14). Risks are scattered across the Problem section, §10, the Non-Functional Requirements and the Alternatives. Several aren't mentioned at all:

* wiping the level (M2)
* the explosion mask (M3)
* recording compatibility (Nit 5)
* near-constant shake (Nit 3)
* a failed Stress test (M5)

**Fix:** add a section with a mitigation or an accepted-risk note for each.

### M7. Marked Approved while "version 1 first?" is undecided *(design, structure, style; also Stage 5)*

M6's exam and M7–M8 change the same art and the same Stress numbers. Without a tagged version 1, there is nothing to roll back to.

**Fix:** decide before approval, or state which way it goes.

### M8. CUJ 3 makes Laser last 11 seconds; the plan says 10 *(design, style; also Stage 6)*

**Fix:** "for 10 seconds; during the last second the cannons blink, then disappear".

### M9. "Wall" means two different things *(style; also Stage 6)*

It means the bricks ("flies up into the wall") and also the screen edges ("bounces off the top wall"). Line 64 uses both meanings in one sentence, which makes the Thru rule easy to misread.

**Fix:** "the bricks" for the bricks, and "wall" only for screen edges.

### M10. "Charge" is never explained before it is used *(style)*

The Overview says the paddle "carries" Fireball, but the CUJs then talk about charges before §2 explains them.

**Fix:** one sentence in the Overview: "Each caught Fireball or Thru capsule gives the paddle one charge (up to 3 of each); each ball that touches the paddle takes one."

### M11. Claims stated as fact without support *(style)*

* "Players learn the whole game within a few minutes"
* "the effects players most often name"
* "read just as well and cost a fraction"
* "the Stress test proves they are enough", about a test that hasn't run yet

**Fix:** attribute each claim ("in the author's playtesting", "the research the author collected"), or say "expected to" / "must prove".

### M12. Goal 7 ends with a tautology *(style)*

"If it is fun, it is fun" adds nothing.

**Fix:** "The author plays Level 1 on the device and judges whether it is more intense than before."

### M13. Future Improvements sits at the wrong heading level *(structure, style)*

It is a subheading of the Non-Functional Requirements, but it's meant to be its own section.

**Fix:** make it a top-level section.

## Nits

1. **The bigger capsule silently changes multiball.** A 16×8 catch area makes multiball easier to catch than today. Mention it. *(design)*
2. **Shake will run almost all the time.** With explosions nearly every frame, "doesn't restart while running" still means constant shake. Consider a cooldown. Say whether Reduce Flashing applies to explosion flashes and the cannon blink. *(design)*
3. **Missing alternatives:** 4 neighbours instead of 8, the other choices for catching a kind again, and Laser limited by shots. *(design)*
4. **Recordings break silently between milestones.** The format goes to version 3 once, but M8–M10 each change the rules, so an M7 recording would fail its checksums under M8 and look like a bug. Raise the version each milestone, or state that the replay tool reports a commit mismatch. *(design)*
5. **Laser shots fired at the edges** start outside the brick grid. Say they fly to the top wall. *(design; also Stage 6)*
6. **Fold tegel.md's "As built" notes into its main text** before adding a pointer. *(design; also Stage 5)*
7. **D4 lives in `docs/planning/concepts_brief.md`,** not tegel.md. *(structure; also Stage 5)*
8. **Some "Reason for Rejection" fields only say "the author chose".** Restate the reason, for Steering for example. *(structure)*
9. **Horizontal rules** don't match the main design's layout. *(structure)*
10. **The capsule design is "proposed" in Open Questions** but settled in §9. *(style)*
11. **Laser-on-B pros and cons contradict each other** (line 259). *(style)*
12. **CUJ 2 doesn't mention breaking bricks on the way down.** "3-brick-wide tunnel" assumes a vertical path. *(style)*
13. **Mixed names:** Fireball / fire / burning, Thru / thru, Slow / Slow ball. Put the code names in code format. *(style)*
14. **"About half" is exactly half** (4 of 8). *(style)*
15. **"About 70 particles"** needs the per-burst count and pool size so it can be checked. "Dozens of bricks" needs an upper limit. *(style)*
16. **A redundant sentence about Thru not breaking a brick twice** (line 168). *(style)*
17. **Wording:**
    * "which now looks burning"
    * "the up to 8 bricks around it"
    * mixed tone (contractions, "you")
    * "a clear message"
    * "the same flat style"
    * "arguably more intense"
    * "which removes the game"
    * "after the damage is done"
    * "players read them instantly"
    * "most Playdate-specific"
    * "needs relief"
    * "This is wanted"

    *(style)*
18. **"The reviewers" are cited without saying who.** A quoted phrase doesn't appear earlier in the document. "CONVENTIONS rule 2" has no file path. *(style)*
