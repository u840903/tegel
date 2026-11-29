# Round 2, Stage 6: Comprehension Test of `docs/designs/speech.md`

**Target:** FeatureRange 1..323, DetailedRange 324..646.
**Reviewer:** egm-comprehension, using re-implementation-standard.md. No extra context; the round-1 reports were not read.
**It read:** CONVENTIONS.md, Makefile, src/platform/main.c, menu.c, debug.h, debug.c, text.h, parts of src/core/types.h and game.c, and the SDK's pd_api_sound.h, pd_api_sys.h, pd_api_gfx.h and pd_api.h.

## Verdict

**Needs revision. 0 Blockers, 8 Majors, 12 Nits.**

A fresh reader can follow the spec. The plan names its modules, API, data and tests well, and the numbers check out:
- MULTIBALL is 1267 ms plus a 390 ms tail.
- The buffers are 2 × 132 KB plus 264 KB.
- Every extreme setting fits in 3 s.

The gaps are in the synthesizer's render steps. Line 332 calls them exact, but they leave several things to guess, and each guess changes the samples. One gap would also break the release build.

**Overlaps with Stage 5:** F1 = Z6. C7 relates to Z5.

---

## Plan (lines 324–646)

### C1 — Major — The "gap before BALL" is undefined for glides and pitch
**Lines:** 403, 459, 466, 472, 477

**Problem:**
- `STEP_GAP_BEFORE` adds "a separate silent segment". Is it a step for the glide and pitch rules?
- Does B glide from IY/ER's values or from the gap's?
- What formants and pitch does the gap have, given that "the filters keep running" through it?
- `PH_SIL` is defined, but neither word uses it.

**Fix:**
- Render the gap as an implicit `PH_SIL` step of its own length, carrying the previous step's pitch and formant targets.
- Say what B glides from.
- Say what `PH_SIL` is for.

### C2 — Major — How the stop envelopes combine with glides is unspecified
**Lines:** 466, 476

**Problem:**
- Does the stop rule replace the glided level or multiply it?
- Is "full" the step's target level or the glided value at that moment?
- At Speed 150 the closure (26 ms) ends before the 40 ms glide does.

**Fix:** use `level(n) = glided_level(n) × stop_env(n)`, where `stop_env` is:
- 0 during the closure;
- for B, a straight rise from 0 to 1 over the rise time, then 1;
- for T, 1 during the burst, then 0;
- 1 for every other kind.

### C3 — Major — Does the hiss band glide, and which band applies next to hiss-free phonemes?
**Lines:** 370, 466, 475

**Problem:**
- `hiss_hz` and `hiss_bw` are not in the glide list.
- Hiss-free phonemes have 0, 0. If the band glides, F → AH sweeps the filter toward 0 Hz. If it jumps, the band changes at the step edge. The output differs either way.

**Fix:**
- Say whether the hiss band jumps or glides. If it jumps, keep the last non-zero band.
- Say whether the hiss resonator uses A = 1 − B − C.

### C4 — Major — Initial state and sampling order are missing
**Lines:** 467–475

**Problem:** the plan doesn't give:
- the starting buzz phase;
- the starting filter histories, and whether they are kept when the coefficients change each block;
- which sample's values a block's coefficients are computed from;
- xorshift's shift values and how its output becomes a number in [−1, 1);
- whether the hiss is added before or after the presence filter.

The determinism test passes whatever is chosen, but two implementers will produce different words.

**Fix:** add a "state and order" bullet:
- phase 0 and histories 0 at the start of each render;
- histories kept across coefficient updates;
- coefficients from each block's first sample;
- `x ^= x<<13; x ^= x>>17; x ^= x<<5`, then noise = `(int32_t)x × (1/2147483648)`;
- output = presence(F3(F2(F1(voiced)))) + hiss_resonator(noise × hiss level).

### C5 — Major — When a word is cut: buffer bounds and the range searched for the peak
**Lines:** 463, 478–480

**Problem:**
- `max ≤ SPEECH_MAX_SAMPLES` is never stated.
- Echo runs "to the end, including the tail", even when the word is cut.
- The peak is searched over all of `work`, which could include stale samples from an earlier, longer render.

**Fix:**
- State `max ≤ SPEECH_MAX_SAMPLES`, and assert it.
- Generate and add the echo only over `[0, n)` with `n = min(length, max)`.
- Find the peak over `[0, n)`.

### C6 — Major — The release build has no `debug_small_font()`
**Lines:** 607, 617

**Problem:**
- Item 80 calls `voicetest_init(debug_small_font())` in every build.
- Every function in `debug.h` has a release stub (lines 36–55), but item 78 gives `debug_small_font` none.
- The release build would fail to link.

**Fix:** add `static inline LCDFont* debug_small_font(void) { return NULL; }` to the release branch, or wrap the call in `#ifdef TEGEL_DEBUG`.

### C7 — Major — The click fallback is a milestone deliverable but is not specified
**Lines:** 208, 585; spec 66, 173

**Problem:** M12 says "Claude builds the fallback in §9 before M13", but:
- `SPEECH_FADE_FRAMES` is not in item 66;
- nothing says how "playing" works with two players;
- nothing says what happens when a third word arrives mid-fade;
- the channel-envelope level has no API outline.

**Fix:** either add a conditional item (built only if M12 hears a click) with the constant, the player state and the rule, or state that the fallback gets its own design pass before it is built.

### C8 — Major — `SPEECH_ENABLED 0` doesn't remove all of speech's memory
**Lines:** 547; spec 176, 314

**Problem:**
- `synth.c`'s 264 KB `work` buffer is always compiled, because `SRC = $(wildcard src/*/*.c)` includes it.
- The plan doesn't say what the Voice screen does when speech is off.

**Fix:**
- Wrap `work` in `#if SPEECH_ENABLED`, or weaken the spec's promise.
- Say what the Voice screen does when speech is off.

### C9 — Nit — Whole-number or float targets?
**Line:** 464

"f1–f3 × head / 100" and similar don't say which. **Fix:** state "computed in `float`".

### C10 — Nit — Fade end points
**Lines:** 479, 510

**Fix:** say the gain is 0 at sample 0 and at sample n−1, changing in a straight line over `SPEECH_FADE_MS × SPEECH_RATE / 1000` samples. The test can then expect exactly 0 instead of ±200.

### C11 — Nit — Voice screen state is underspecified
**Lines:** 597–602

**Undefined:**
- whether the Word row wraps or stops at its ends;
- which row is selected when the screen opens;
- what B does a second time after a hidden word;
- whether `srand` runs once or on every open;
- the text positions and row height.

**Fix:** one line each, for example x = 8, y = 4 + row × 14.

### C12 — Nit — The spec and the plan disagree on where values are printed
**Spec lines:** 93, 189. **Plan line:** 603.

The spec says the console gets the values "in the Simulator", but item 77 logs them on the device too. **Fix:** make the two match.

### C13 — Nit — The FIREBALL length is wrong
**Line:** 431

With the defaults, FIREBALL is about 1.23 s, not about 1.25 s.

### C14 — Nit — `main.c` has no `kEventLock` case yet
**Line:** 563

**Fix:** write "add a `kEventLock` case that calls `speech_stop()`".

---

## Spec (lines 1–323)

### F1 — Nit — Wrong goal number for "Clarity wins"
**Lines:** 65, 206

"(Goal 2)" should be "(Goal 1)". This is the same as Z6.

### F2 — Nit — U clearing the fire charges is not explained
**Line:** 164

**Fix:** add "(the paddle holds one kind of charge; a U catch replaces fire, see powerups.md)".

### F3 — Nit — Terms used without a definition
- "Fast start" (line 61) is not described.
- "Head size" (line 206) is defined only in item 69.
- "after Klatt" (line 18) has no citation until line 143.

**Fix:** add a short definition for each.

### F4 — Nit — Who "Claude" is
**Lines:** 93, 189, 193, 212

**Fix:** add to "Terms used here": "*Claude* is the coding agent that implements this plan; *the author* is the project owner."

### F5 — Nit — What the Debug options do while Voice is open
**Line:** 180

The spec doesn't say that choosing Stress or Fast start from Voice leaves the screen and starts that mode, or that the overlay is hidden while Voice is open.

**Fix:** add one sentence to §6.

### F6 — Nit — Echo repeats after the tail are cut off
**Line:** 132

**Fix:** say "repeats after the tail are cut; the fade-out hides the cut".

---

## Checked and found sound

- The SDK calls exist with the stated signatures: `newSampleFromData`, `setPlayRange`, `play(player, repeat, rate)`, `isPlaying`, `getCurrentTimeMilliseconds`, `setVolumeModulator`, `kEventLock`, and `LCDRect` {left, right, top, bottom}.
- `game->settings.stress` is the in-play copy (`game.c` lines 207 and 275), so Stress stays silent as described.
- The memory numbers, the length arithmetic and the extremes all fit.
- `text_append` / `text_append_int` exist, and the small font is already loaded in `debug_init`.
