# Stage 9: Implementation Readiness of `docs/designs/speech.md` (lines 324–595)

**Reviewers:**
- egm-implementation-readiness (R), using implementation-readiness-standard.md.
- egm-codebase-details (K), using implementation-readiness-standard.md, checked against the code and the SDK 3.1.2 headers.
- egm-style (W).

**Checked by the parent:**
- K2 holds. The SDK manual says `sampleplayer->play` with `repeat` 0 "loops endlessly".
- K11 holds. `newSampleFromData` takes `int byteCount` (pd_api_sound.h:100).
- K1's stack limit holds. `common.mk:102` has `-Wstack-usage=8192`.
- K16 holds. The Makefile's allocation grep (line 77) covers `src/core` only.

## Verdict

**Not ready. 1 Blocker, 14 Majors after merging duplicates, plus Nits.**

What is sound:
- The file list for each milestone.
- The `SRC` wildcard build.
- Every SDK function named exists in 3.1.2.
- The `main.c` hook points match the code.
- Each milestone leaves a tree that builds.

The gaps are in three places: the render pipeline's working memory, the playback state, and the Voice screen. Many of them repeat findings from Stages 5–8. The Stage 8 proposal to make playback and the Voice screen smaller (I1, I2) would remove about half of the Majors below. Those Majors are marked **[I1]** or **[I2]**.

---

## Blocker

### B1 — The render pipeline has no working buffer; samples overflow before they are scaled
*Sources: K1, R1, also C1, I7. Lines 419, 424–442, 167, 219, 312.*

- `speech_render` writes `int16_t* out`.
- The resonators gain a lot at resonance. The echo (step 3) adds onto `out` before the peak scaling (step 5).
- Values wrap or clip before the peak is known, so the test "peak = `SPEECH_PEAK`" cannot pass.
- The fix needs a float buffer of 176 KB. That cannot go on the stack, because the device build limits stack use to 8 KB.

**Fix:**
- `synth.c` owns `static float work[SPEECH_MAX_SAMPLES]`, shared by both words because rendering happens one word at a time.
- Steps 2–4 run in `work`. Step 5 finds the peak, then writes the scaled, clamped values to `out`.
- If the peak is 0, write zeros.
- Change the memory figure in §8 and the Non-Functional Requirements to 352 KB.

---

## Majors

### J1 — `play` must be called with `repeat` 1; 0 loops forever
*Source: K2. Lines 495, 503.*

Write out the call: `sampleplayer->play(p, 1, 1.0f)`.

### J2 — `newSampleFromData` takes bytes, not samples
*Sources: K11, C21. Line 495.*

Write out the call: `newSampleFromData((uint8_t*)buffers[w], kSound16bitMono, SPEECH_RATE, SPEECH_MAX_SAMPLES * (int)sizeof(int16_t), 0)`. Say that `setPlayRange` takes sample frames.

### J3 — The player state goes wrong: volume is never reset, a fading player gets reused, the "playing" word goes stale **[I1]**
*Sources: R4, K3, also Z4, C11. Lines 186, 499–505.*

**Fix if two players stay:**
- Start sequence: `stop` → `setSample` → `setPlayRange(0, len)` → `setVolume(1, 1)` → `play(p, 1, 1.0f)`.
- "Playing" means `isPlaying(current)`; otherwise the word is `SPEECH_NONE`.
- Starting a word on a player that is still fading stops that player first.

**Fix if I1 is accepted (one player):** only the `isPlaying` rule is needed.

### J4 — On the Voice screen, A, B and the quiz are ignored while the same word plays, and fades never finish **[I1]**
*Sources: R5, R6, K4, also Z1, C8. Lines 204–206, 502–504, 551, 553, 564.*

**Fix:** add `speech_play(w)`, which stops and then plays without applying the rule. The screen's A, B and the quiz call it. B is mapped explicitly. With no fade on the screen, nothing needs to be stepped while `speech_frame` is skipped.

### J5 — `SPEECH_NONE` and the `speech_decide` types are undefined
*Sources: R8, K8, W10, also C10. Lines 396, 498, 524.*

**Fix:**
- Add `SPEECH_NONE` as −1, outside the X-macro list, so arrays sized `SPEECH_WORD_COUNT` are not shifted.
- If `speech_decide` stays, give it a C signature and a named enum. List every case, including `(w, NONE)` → ignore.
- Move it out of the "Tests" item into item 68 or 73.
- Under I1 the enum is not needed.

### J6 — The `Phoneme` struct cannot store AY's two targets
*Sources: R2, K9, W3, also C2. Lines 374–386, 410.*

**Fix:**
- Stage 8 recommends writing FIREBALL with AH · IY steps (adding `PH_IY` or reusing a vowel) and dropping the special case.
- The other choice is `f1_end..f3_end` fields, with the glide rule stated.
- Give ER's values too.

### J7 — No phoneme lengths or word step values, so the length and extremes tests can't be predicted, and likely overflow 2 s
*Sources: R3, K28, W4, W5. Lines 332, 382–386, 409–410, 464.*

- No `ms`, `closure_ms`, formant or level values are given, and there are no step tables for either word.
- A rough estimate: Speed 50 alone gives about 1.8 s of word, plus the gap and a 390 ms echo tail, which is about 2.25 s. That is more than 2.0 s. Echo delay 300 alone adds a 900 ms tail.

**Fix:**
- Give a starting table with `ms` and `closure_ms` for each phoneme, and the step lists for both words. Name the formant source (Peterson & Barney 1952 or Klatt 1980).
- Give a length budget.
- Decide what happens when the budget is broken: raise `SPEECH_MAX_SAMPLES` to 3 s and update the memory figure, or narrow the Speed and Echo-delay ranges.

### J8 — Step fields have no defaults, and the first step has no starting values
*Sources: K14, R11, also C3. Lines 145, 397–402, 425, 432.*

**Fix:**
- Every step must set `pitch_pct` (50–200) and `level_pct` (0 means silent).
- Step 0 starts at its own targets, with no glide in.
- Pitch starts at step 0's `pitch_pct`.
- Remove "may" on line 145.

### J9 — The length test needs an expected length and a rounding rule
*Sources: R9, K10, also C4. Lines 420–422, 440, 458.*

**Fix:**
- Expose `int speech_word_length(SpeechWord, const Voice*)`, and have `speech_render` use it.
- Samples per step: `ms * SPEECH_RATE / 1000` in whole numbers, after applying speed and stretch as whole numbers. Compute each step separately and add them up.
- Tail: `echo > 0 ? 3 × echo_ms` worth of samples : 0.
- Say which durations scale with speed (closure, glide, B rise, T burst).

### J10 — The noise reset is not specified, so the determinism test can fail
*Sources: K12, R12, also C6. Lines 435, 443, 457.*

**Fix:** the xorshift state is a local in `speech_render`, set to a fixed nonzero constant at every call.

### J11 — The Voice screen's text can't be drawn with the game font **[I2]**
*Sources: K6, also C9. Lines 546, 553.*

**Fix:** use the debug overlay's small font, Roobert-10-Bold, which `debug.c:19` already loads. Expose it rather than loading it again.

### J12 — `debug_frame_end` needs arguments, and the Debug menu's Voice option changes Settings
*Sources: K5, K13, R16, R17, also C18, Z8, I5. Lines 557–559, 564.*

- `debug_frame_end(const Game*, const GameInput*)` reads `input->crank_hundredths`. In Voice mode, pass `&game` and a zeroed `GameInput`.
- `on_debug` (menu.c:27–30) sets `fast_start` and `stress` from the menu choice and turns the overlay on. So "Voice doesn't change Settings" is false as written.
- **Fix:** write the new `on_debug`. `DEBUG_VOICE` returns early after `voicetest_set_active(true)`. Also change the `addOptionsMenuItem` count from 4 to 5.

### J13 — The voice setting table, `Voice` field names and crank step are not defined anywhere code can share **[I2, I3]**
*Sources: R7, K25, R21, also C15, Z11, M5, I3. Lines 355–368, 414, 464, 548–552.*

- The extremes test, the Voice screen and the printed line all need the ranges and steps.
- The `Voice` field names are not given.
- Glide is missing from §6.
- The crank's fine step is undefined.

**Fix:**
- One `VoiceParam` table in `synth.c` (label, define name, field, min, max, step). The test, the screen and the printed line all iterate it.
- Give the field names.
- Drop the crank (I2), or define its step.

### J14 — Wording and tuning numbers that make the spec unreadable as a spec
*Sources: W1, W2, W6, W7, K19. Lines 364, 366, 431–440.*

- `VOICE_ECHO_PCT` is described as "this much quieter", but the formula makes each repeat 35 % *as loud*.
- `VOICE_HISS_PCT` scales all hiss, not only F and T.
- These numbers have no names, which breaks line 331's rule: pulse width, B rise 20 ms, T burst 15 ms, minimum width 40 Hz, frequency cap 0.45 × rate, tail 3 × delay.
- "Loudness" means four different things.

**Fix:**
- Correct both descriptions.
- Name the constants in item 66 (`SPEECH_PULSE_PCT`, `SPEECH_B_ONSET_MS`, `SPEECH_T_BURST_MS`, `SPEECH_MIN_BW_HZ`, `SPEECH_MAX_F_PCT`, `SPEECH_ECHO_REPEATS`).
- Use fixed terms: source level, step gain, hiss gain, echo feedback.

---

## Nits

| ID | Sources | Lines | Issue → Fix |
|---|---|---|---|
| N1 | R10, K7, C13 | 405–407 | `speech_word_check` can't name the step → `WordError { int step; const char* reason; }`, as `LevelError` does. |
| N2 | R13, W8, C13 | 461 | The RMS floor has no value → give one (for example `SPEECH_PEAK / 8`). Drop the int16-range assertion, which is always true. |
| N3 | W9 | 480 | M11 pass "recognizable" can't be measured → "the author names each WAV without being told which it is". |
| N4 | R14, W21 | 502 | The fade is written only for 2 frames → make it linear over `SPEECH_FADE_FRAMES` (or drop it under I1). |
| N5 | R15, K26 | 416–418 | `VoicePreset` is undeclared, and Robot's other values are unstated → declare it, "defaults + overrides" (or drop it under I2). |
| N6 | R19, K17 | 446–452 | The `speech-wav` recipe, `.PHONY`, binary path and .gitignore are missing. "Default and each preset" renders Announcer twice. |
| N7 | K16 | 471 | Rule 15 "never allocates" is not enforced → extend the Makefile:77 grep to `src/speech` for the allocation functions. |
| N8 | K18 | 444, 452 | The device link may need `-lm` for `cosf`/`expf`. Unused code is removed at link time, so a failure first shows in M12 → add a check in M11. |
| N9 | R20, K15, also C19, Z13 | 468–471 | Item 72 drops the rule 2 change from §10. |
| N10 | R22, K27 | 497 | With `SPEECH_ENABLED 0` the 176 KB buffers still exist → wrap them in `#if`. |
| N11 | K20, also Z10, F1 | 189, 500 | The claim that `fx_frame` makes a Stress check is false → remove it. |
| N12 | K21 | 498, 501 | The kind is in `e->data`. Range-check it the way `fx.c:313` does before using it as a table index. |
| N13 | K22, R18 | 546 | Reuse render.c's `draw_text` helpers (static today) instead of a third copy. Name the clear and dirty-rect calls. |
| N14 | K23 | 564 | Opening Voice mid-shake or mid-invert leaves the display offset or inverted → reset `setOffset` / `setInverted` on entry. |
| N15 | K24, also I6 | 496, 506 | Render timing must not reset the frame timer. Use `getCurrentTimeMilliseconds`, and call `debug_skip_frame_timing()` after a re-render. |
| N16 | R12 | 433, 438 | The pulse width, fade shape and `closure_ms` > step length are unspecified. |
| N17 | W12–W20, W22–W24 | various | Wording: a repeated caveat (332/353), "stored in the code", subjective adjectives (360), informal names in formulas (421–423, missing `/ 100`), mixed filter notation (430), tense (419), an over-broad determinism claim (443), an imperative in a description (495), unclear exam wording (528, 531, 587), "20.8 + 0.5" → 21.3 ms (588). |

---

## Traceability

| Item | Raw findings |
|---|---|
| B1 | K1, R1 (C1, I7) |
| J1 | K2 |
| J2 | K11 (C21) |
| J3 | R4, K3 (Z4, C11) |
| J4 | R5, R6, K4 (Z1, C8) |
| J5 | R8, K8, W10 (C10) |
| J6 | R2, K9, W3 (C2) |
| J7 | R3, K28, W4, W5 |
| J8 | K14, R11 (C3) |
| J9 | R9, K10 (C4) |
| J10 | K12, R12 (C6) |
| J11 | K6 (C9) |
| J12 | K5, K13, R16, R17 (C18, Z8, I5) |
| J13 | R7, K25, R21 (C15, Z11, M5, I3) |
| J14 | W1, W2, W6, W7, K19 |
| N1–N17 | see the Sources column |

## Decisions the author must make before fixing

These came up in Stage 8 and change what several fixes look like:
1. **One player and a hard cut first (I1)**, instead of two players with a fade. Accepting this removes most of J3, J4 and J5.
2. **A smaller Voice screen (I2):** no Robot preset, no scored quiz (a hidden word instead), no crank. Accepting this removes most of J13, N4 and N5.
