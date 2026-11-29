# Round 2, Stage 9: Implementation Readiness of `docs/designs/speech.md` (lines 324–646)

**Reviewers:**
- egm-implementation-readiness (R) and egm-codebase-details (K), both using implementation-readiness-standard.md;
- egm-style (W).

No extra context was given, and the round-1 reports were not read.

**Checked by the parent:**
- R4/K2: the SDK has no `getFont` (`pd_api_gfx.h:203` has only `setFont`). `render.c` draws with the current font, and `debug.c:187–191` sets the small font and then the game font again.
- R5/K5: the device link is `$(CC) $(OBJS) $(LDFLAGS) $(LIBS)` with no `-lm` (`common.mk:158`); only the Simulator link has `-lm` (`common.mk:167`).

## Verdict

**Not ready. No Blockers. 9 Majors after merging, plus Nits.**

These parts are precise and accurate:
- the module split and the API;
- the data layout and the rule;
- every SDK call (checked against the 3.1.2 headers);
- the Makefile hooks and the arithmetic.

But three gaps would make the first build fail or behave wrongly:
- the release build doesn't link;
- the game text comes back in the wrong font after the Voice screen;
- the static work buffer leaks old data into the peak and the echo.

Several Majors repeat round-2 Stage 6–8 findings. **[I#]** marks where Stage 8 proposed a simpler fix.

---

## Majors

### J1 — The release build fails: `debug_small_font()` has no release stub
*Sources: R3, K1, also C6. Lines 605–607, 617.*

`main.c` calls `voicetest_init(debug_small_font())` in every build. `debug.h` gives every function an empty inline stub for release builds; this one has none.

**Fix:** add `static inline LCDFont* debug_small_font(void) { return NULL; }` to the release branch.

### J2 — After the Voice screen, game text draws in the wrong font
*Sources: R4, K2. Checked by the parent. Lines 591–592, 597, 617.*

- `voicetest_init` gets only the small font.
- The SDK has no `getFont`, so the screen can't put the game font back.
- The score bar and banners would then draw in Roobert.

**Fix:** `voicetest_init(LCDFont* small_font, LCDFont* game_font)`. Each frame: `setFont(small)`, draw, `setFont(game)`, the same way `draw_overlay` does. Item 80 passes `font`.

### J3 — The static work buffer isn't cleared or bounded, so old data reaches the peak and the echo
*Sources: K3, R2, also C5. Lines 463, 478–480.*

- `work` is reused between renders.
- The echo tail is never written before the echo adds to it.
- The peak is searched over the whole array.
- `max` has no stated upper limit.
- So a short word after a long one gets the wrong peak, and the peak test fails in the extremes loop.

**Fix:**
- `n = min(full length, max)`, with `max ≤ SPEECH_MAX_SAMPLES` asserted.
- Step 1 zeroes `work[0, n)`.
- Steps 2–5 touch only `[0, n)`, and the peak is found over `[0, n)`.

### J4 — How glides combine with stops, the gap and the hiss band is undefined **[I4]**
*Sources: R1, K9, also C1, C2, C3. Lines 464–477.*

The plan doesn't say:
- whether a glide starts from the previous target or from the gated value (for example the hiss after T);
- whether B's rise multiplies the glided level or replaces it;
- what targets the gap has, and what B glides from;
- whether `hiss_hz` / `hiss_bw` glide, and what happens with hiss-free phonemes (a band of 0, 0 is a 0 Hz filter);
- what the pitch does during the gap.

**Fix: one model.**
- A glided value moves in a straight line from the previous step's *target* to this step's target.
- Output level = glided value × gate:
  - the voice gate is 0 during the closure and the gap; for B it rises from 0 to 1 over `SPEECH_B_RISE_MS`; otherwise it is 1;
  - the hiss gate is 0 during the closure, 1 for `SPEECH_T_BURST_MS`, then 0 for stops.
- The hiss band takes the step's values when its hiss > 0, and otherwise keeps the previous band. It changes at once, without a glide.
- The gap is a SIL step that keeps the previous step's formants and pitch (Stage 8 I4).
- A step's closure is limited to the step's length.

### J5 — The device link needs `-lm`; make it unconditional and move it to M11
*Sources: R5, K5. Checked by the parent. Lines 494, 576.*

- `synth.c` is in the device build from M11 onwards, because `SRC` is a wildcard.
- But the plan only adds `-lm` "if the link reports" missing functions, in M12.

**Fix:**
- Item 70 adds `ULIBS = -lm` before the `include` of `common.mk`.
- The M11 Claude checks include a device build: `make`, then `make DEBUG=1`.

### J6 — `setPlayRange` for a sample played once is undocumented **[I2]**
*Sources: K4, R10, also M3. Lines 552, 555.*

- If the range is ignored, `isPlaying` stays true for 3 s.
- For a cut word, an inclusive end points one past the buffer.

**Fix:**
- Preferred (Stage 8 I2): create each sample with the word's exact byte count, and drop `setPlayRange`.
- Otherwise: add an M12 Simulator check that logs `isPlaying` and `getOffset`, and a polling fallback.

### J7 — No test checks the length arithmetic **[I7]**
*Sources: R6, also I7. Lines 501–514.*

"`speech_render` returns `speech_word_length`" compares the code against itself.

**Fix:** add hand-computed cases:
- one AH step at Speed 100, Echo 0 → 1984 samples;
- the same at Speed 50 → 3969;
- Gap 40 at Speed 80 → +1102;
- the Echo 35 / 130 ms tail → 8599;
- MULTIBALL with the defaults → the exact sum.

Also test that Echo 0 gives no tail, and that `out[n, max)` is zero.

### J8 — The timeline's size and storage are undecided
*Source: K6. Lines 398–407, 464.*

There is no maximum step count. The implementer has to choose where the timeline lives.

**Fix:**
- `SPEECH_MAX_STEPS 32` in `config.h`.
- A fixed timeline array, local or static.
- `speech_word_check` rejects `count > SPEECH_MAX_STEPS`, with a test.

### J9 — Exam steps without a stop or pass condition, and a test that can't be measured
*Sources: W2, W3, W4, W5, W6. Lines 504, 526, 632, 635, 638.*

- M11's "on the way to an announcer?" is never used.
- "Tune until you like it" has no end.
- The echo retry loop has no step size or end.
- The normal-game run has no length.
- "The right step index and a reason" can't be asserted.

**Fix:**
- Record the M11 answer for M13; it is not a pass condition.
- Tune until the announcer question gets a yes.
- Lower Echo by 10 and repeat until the echo tally ≥ the dry tally, or Echo reaches 0.
- The normal game runs at least 120 s, with at least two M and two F catches.
- The test checks `error->step == index` and `error->reason != NULL`.

---

## Nits

| ID | Sources | Lines | Issue → Fix |
|---|---|---|---|
| N1 | W1 | 332, 463–472 | "Step" means both a word step and a render stage → call the render stages "passes". |
| N2 | K7 | 364, 397, 407 | GCC gives an enum with no negative values an unsigned type: `(SpeechWord)-1` becomes UINT_MAX, and `< 0` checks trip `-Wtype-limits` → put `SPEECH_NONE = -1` in the enum as its first member; cast to `int` before range checks. |
| N3 | K8 | 473 | `SPEECH_PULSE_PCT/100` is 0 in whole-number maths → `/ 100.0f`. |
| N4 | R8, K10 | 403–407, 460 | Flag values are not given; unknown flag bits are not rejected; a stop's `ms` can be shorter than its closure → `STEP_STRETCH = 1`, `STEP_GAP_BEFORE = 2`; reject `flags & ~3`; reject a stop whose `ms` ≤ `closure_ms`. |
| N5 | R9, K11 | 497 | The `src/speech` allocation grep is not written out → give the exact recipe line. |
| N6 | R11, K15 | 589–603, 612 | Voice-screen details: where its `Voice` lives (starts from `voice_default`), Word row wraps or stops at the ends, a "revealed" flag, B before anything has played, layout (x, 12 px rows), text format; `CUT` from the start-up render never reaches the screen (`speech_was_cut()`); `set_active(false)` does nothing when the screen isn't open. |
| N7 | R12, K17, also C8 | 176 | The 264 KB `work` buffer stays when speech is off (the Simulator keeps it) → wrap it in `#if`, or reword the promise. |
| N8 | R13 | 326, 620–626 | "Document updates for that milestone", but `CLAUDE.md` is updated only in M13 → add it to M11 and M12. |
| N9 | R14, also C7, I5 | 208, 585 | `SPEECH_FADE_FRAMES` is undefined → see the click-fallback decision. |
| N10 | R7, K16, W7, also C13 | 431 | FIREBALL is 1.23 s, not 1.25 s. |
| N11 | K12 | 397, 486 | WAV file names need the word names in lowercase → `tolower`. |
| N12 | K13 | 533 | `words.h` (not only `words.c`) must include `core/types.h` for `speech_pick`. |
| N13 | K14 | 220, 475, 518, 596, 601 | Use `LCD_SCREEN_RECT`; note the duplicate xorshift; drop `rand()`; write `sampleplayer->newPlayer` (`fileplayer->newPlayer` also exists). |
| N14 | W8–W29 | various | Wording: "dip" shorthand, "outside the list", "adjusted for the speaker", "whole numbers" → `int`, units in the "What it does" column, `*` vs `×`, "rises to full" → "to the step's voice level", "ring dies out", "trig names", the UBSan claim, "Real tuning", fragment at 533, `POWER_KIND_COUNT` range end, "No rule.", "the switch", a sentence at 584 that is hard to read, passive voice at 601–602, cause and effect reversed at 613, filler at 618, the announcer question marked as the author's judgment. |

---

## Traceability

| Item | Raw findings |
|---|---|
| J1 | R3, K1 (C6) |
| J2 | R4, K2 |
| J3 | K3, R2 (C5) |
| J4 | R1, K9 (C1, C2, C3, I4) |
| J5 | R5, K5 |
| J6 | K4, R10 (M3, I2) |
| J7 | R6 (I7) |
| J8 | K6 |
| J9 | W2, W3, W4, W5, W6 |
| N1–N14 | see the Sources column |

## Decisions still open for the author (from Stage 8)

1. **Frame-time bar:** is "no extra dropped frames" enough, or do you want a margin in ms?
2. **Click fallback:** if the cut-in clicks, ignore a different word while one is playing (this changes CUJ 3b), or design the two-player fade?
3. **Re-creating samples on the Voice screen:** may the debug screen free and re-create samples, as a written exception to rule 2? This is what resolves J6 the simple way.
4. **Goal 7's scope:** are the M and the L dip tuned through code changes?
5. **`SPEECH_ENABLED 0`:** silent, or zero memory?
