# Round 2, Stage 8: Intermediate Zoom Out of `docs/designs/speech.md`

**Target:** docs/designs/speech.md, lines 1–646. It has not been edited since round 2 began.
**Reviewer:** egm-zoom-out, with zoom-out-standard.md.
**It read:** the target; the round-2 reports for Stages 5–7; speech_brief.md; CONVENTIONS.md; src/platform/debug.c (frame timing); pd_api_sound.h; and the SDK manual entries for `setPlayRange`, `newSampleFromData` and `freeSample`.

**Checked by the parent:**
- I3 holds. `debug_frame_start` (`src/platform/debug.c:50–75`) measures the time between one update's start and the next with `getElapsedTime`/`resetElapsedTime`. "Longest" and "dropped" (over 25 ms) are both measured on that interval. The 5-second log line already prints the average.
- I2 holds. `freeSample` exists (`pd_api_sound.h:102`).

## Verdict

**No Blockers. 3 Majors and 4 Nits.**

The architecture still holds. Two things are wrong with the round-2 findings as a set:
- **Too much synthesizer detail.** The fixes for C1–C5 would turn the render section into a spec for exact sample-for-sample output that nobody uses. The cause is one over-claim at line 332.
- **The frame-time arguments use the wrong number.** Z1/M2 and M6 debate a bar measured on a number that can barely show the cost in question.

One structural change, making each sample exactly the word's length, removes M3.

---

## I1 — Major — Line 332 claims more exactness than the design needs, and that invites C1–C5
**Lines:** 332, 463–482

**What is wrong:**
- Line 332 calls "the rendering steps and their order, the arithmetic" exact.
- That turns every unstated detail into a defect: the buzz phase, the filter history, which sample a block's coefficients come from, xorshift's shifts, where the hiss is added.
- Exact samples serve no one:
  - there is one implementer;
  - the defaults are replaced by tuning by ear;
  - the determinism test only needs "same build, same input, same output".

**Fix:**
- Narrow line 332: "Exact: module boundaries, API, data layout, the speaking rule, the length arithmetic and the tests. The render steps describe the method; details not stated (initial phases, filter history, noise generator internals) are the implementer's choice, as long as the tests pass."
- Then add only the choices that change what is heard or are needed for correctness: C1, C2, C3 and part of C5.

## I2 — Major — Make each AudioSample exactly the word's length; this removes M3
**Lines:** 152–153, 159, 172, 302–307, 463, 518, 550, 552, 558

**What is wrong:**
- "Playing" depends on `setPlayRange` ending a sample that is played once. The C manual documents it only for ping-pong looping.
- Several pieces exist only to work around that:
  - the play-range call;
  - the "inclusive end makes no difference" argument;
  - zero-filling the buffer up to `max`;
  - under M3's fix, a new Open Question and a polling fallback.

**Simpler shape:**
- Keep the fixed static buffers.
- Create each sample with `byteCount = length[w] * 2`. A sample played once ends at the end of the word, which is documented behaviour.
- `speech_play` drops `setPlayRange`.
- `speech_set_voice` (Voice screen only): `stop`, then for each word: `freeSample` the old sample, re-render, and `newSampleFromData` with the new length. Nothing plays between the free and the new sample, and `speech_play` calls `setSample` every time.

**The no-allocation rule:**
- This keeps to its intent. While the Voice screen is open the game is frozen.
- It does not keep to the wording item 72 would add. Item 72 should say: "`newSampleFromData` and `freeSample` are called only from `*_init`, and from `speech_set_voice`, which only the debug Voice screen calls."

**What it resolves:**
- M3, fully.
- The inclusive-end caveat and the zero-filling.
- Not N1: the echo tail is still part of the sample, so one sentence must accept it.
- Not C5, beyond its point about stale samples after the word.

**Also update:** §3 line 153. The "buffers sized to each word" alternative stays true, because the buffers stay fixed.

## I3 — Major — The frame-time bar uses a number that can barely show a 0.2 ms cost
**Lines:** 32, 40–44, 159, 197, 577–585, 635, 640

**What is wrong:**
- The debug timer measures the time between update starts. That follows the 50 Hz display pacing, so 0.2 ms of extra work shows up only when a frame is already close to its limit.
- "Longest frame + 0.5 ms" therefore mostly measures jitter. Z1/M2's extra runs would steady a number that answers the wrong question.
- The baseline does not need a separate M11 build. The M12 build with silent Stress costs the same per frame as no speech, because `speech_frame` returns at once. The silent run that Z1 wants to drop *is* the right baseline.
- The M13 Stress rerun adds nothing. The cost of mixing doesn't depend on the tuned values.

**Fix:**
- Goal 5 becomes:
  - "No synthesis during play.
  - In M12, on one build: Stress (silent) for 120 s, then Stress with words playing (a local build) for 120 s.
  - Pass: no more dropped frames with words than without.
  - The longest and average frame are reported, not gated."
- Drop the M11 baseline build and the M13 Stress rerun.
- Keep M13's normal game with the overlay as a check by ear and eye.
- Optionally, log the 5-second average of the overlay's `work` value. Add it only if the dropped-frame result is unclear.

## I4 — Nit — Write the gap before BALL as a silence step (resolves C1)
**Lines:** 146, 364, 378, 403, 459, 477

- Write the words as `… IY · SIL · B …`. The SIL step carries a `STEP_GAP` flag, meaning "length = `VOICE_GAP_MS`". This replaces `STEP_GAP_BEFORE`.
- Add one rule: "a silence step keeps the previous step's formant and pitch targets".
- Then every step follows the same glide, pitch and length rules. The special segment in the length arithmetic disappears, and `PH_SIL` gets a use.

## I5 — Nit — The first click fallback should need no code
**Lines:** 66, 173, 208, 274–279, 585

- First fallback: a different word doesn't cut in while a word plays. `speech_should_play` becomes "caught is a word and nothing is playing". That is one line and one test row.
- This changes CUJ 3(b), so it needs the author's OK.
- If the author refuses it, the two-player fade gets its own short design before it is built.
- Delete the channel-envelope level and `SPEECH_FADE_FRAMES` from §9.

## I6 — Nit — M1 is mostly met already
**Lines:** 46, 205, 360, 446–452, 632

- Three of the four named fixes already have rows:
  - loud F → Hiss;
  - gap before B → Gap before BALL;
  - long L → BALL stretch.
- Only the raised M and the L dip are per-phoneme values.
- Adding per-phoneme rows would bring a second kind of setting, for two values.

**Fix:**
- Take option (b). Say which row covers which fix.
- Add to M13: "Fixes to single phonemes are code changes, made in rounds of `make speech-wav` and `make install DEBUG=1`."
- Goal 7: "the voice-wide settings can be tuned without code".

## I7 — Nit — `speech_word_length` duplicates `speech_render`'s return value
**Lines:** 455–462, 506

The test compares the two functions, which checks the code against itself.

**Fix:**
- Make the length arithmetic internal.
- Have the test check the rendered lengths against the hand-computed values (line 431, corrected per C13).

---

## Proposed fixes to accept / shrink / reject

| ID | Decision | Why |
|---|---|---|
| Z1 / M2 | **Shrink, and change what is measured** | Drop the M11 baseline build and the M13 Stress rerun. The silent M12 run is the baseline. Gate on dropped frames (I3). |
| C1 | **Accept, through I4** | The gap is a SIL step that keeps the previous targets. |
| C2 | **Accept** | One line: level = glided level × stop envelope. |
| C3 | **Accept, shrunk** | The hiss band jumps at step edges; hiss-free phonemes keep the last non-zero band. Without this, a 0 Hz filter is a correctness bug. |
| C4 | **Reject, except one clause** | No one needs identical output across implementers. Keep only "all synthesizer state starts at zero on every render". |
| C5 | **Shrink** | One sentence: `max ≤ SPEECH_MAX_SAMPLES`; with `n = min(length, max)`, steps 2–5 work on `[0, n)` only. |
| C6 | **Accept** | A real release link failure. Add the release stub. |
| C7 | **Shrink** | Specify only the fallback that needs no code, if the author agrees; otherwise design the two-player fade later (I5). |
| C8 | **Shrink** | "Speech is silent and creates no player." The Voice screen opens and plays nothing. Leave the `work` buffer as it is, unless the author wants zero memory. |
| M1 | **Shrink to (b)** | See I6. |
| M3 | **Replace** | Samples of the word's exact length (I2). No Open Question and no polling. |
| M4 | **Accept** | Goal 2 → Goal 1. |
| M5 | **Accept, shrunk** | One line naming the 11 controls. |
| M6 | **Accept** | "No synthesis during play; no extra dropped frames." |
| M7 | **Accept, shrunk** | One Terms block after the Overview. |

**Earlier Nits:**
- N1: accept the echo-tail behaviour in one sentence.
- Z3: keep `speech_word_check` only if the tests use it.
- Z4: use `getCurrentTimeMilliseconds() & 1`.
- N3/Z8: add the build-time alternative in two lines.

---

## Decisions only the author can make

1. **The frame-time bar.** Is "no extra dropped frames" enough? Or do you want a number-based margin, which needs repeated runs or a new log field?
2. **The click fallback.** If the cut-in clicks, may a different word simply be ignored while a word plays? That changes CUJ 3(b). Or should the two-player fade be designed instead?
3. **Re-creating samples on the Voice screen.** May `newSampleFromData` and `freeSample` be called from the debug Voice screen, as a written exception to CONVENTIONS rule 2?
4. **Goal 7's scope.** Is it acceptable that the M and the L dip are tuned through code changes rather than on the screen?
5. **`SPEECH_ENABLED 0`.** Does it mean "silent", or "zero memory"?
