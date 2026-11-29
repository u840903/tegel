# Stage 6: Comprehension Test of `docs/designs/speech.md`

**Target:** docs/designs/speech.md. FeatureRange 1..323, DetailedRange 324..595.
**Reviewer:** egm-comprehension, with re-implementation-standard.md. No extra context; it read the files the design names.
**Context it read:** docs/planning/speech_brief.md, CONVENTIONS.md, Makefile, src/platform/main.c, menu.c, fx.c, input.c, debug.h, src/core/types.h (events, PowerKind), game.c (catch events), level.h (`level_check`). It did not read tegel.md or powerups.md.

## Verdict

The feature spec (1–323) is clear for a newcomer. It has only small gaps in definitions and consistency.

The Detailed Implementation Plan (324–595) does **not** meet the re-implementation standard. Line 332 says "the rendering steps and their order" and "the data layout" are exact, but a fresh implementer would still have to make design choices on their own:
- where the pre-scale buffer lives;
- how AY is stored;
- what the step fields default to;
- how ms become samples;
- the buzz waveform;
- the fade timing.

The test-screen API also contradicts itself. There are no Blockers, but enough Majors that two people would build code that sounds or behaves differently.

**Cross-stage note:** C8 and C11 overlap with zoom-out findings Z1 and Z4. C15 overlaps with Z11. F1 overlaps with Z10. F2 overlaps with Z12. Those findings were reached independently.

**Spot-checked by the parent:** C9 holds. `src/platform/main.c:17` says the game font has "capitals A-Z, digits and space only".

---

## Detailed Implementation Plan (324–595)

### C1 — Major — No working buffer for echo, fade and peak scaling; the memory budget may be wrong
**Lines:** 419, 440–442, 167, 219, 312

**Problem:**
- `speech_render` writes into `int16_t* out`.
- Step 3 adds the echo in place (`out[i] += out[i − delay] × …`). Step 5 then scales to a peak and "clamp[s] every value to the int16 range before converting it". That wording implies an unclamped float (or wider) value in between.
- If the echo runs on int16 data, it can overflow before scaling. Writing the voice straight into int16 would clip before the peak is known.
- The plan does not say where that in-between buffer lives. It also says the function "never allocates" and the memory total is "176 KB". A static float buffer of `SPEECH_MAX_SAMPLES` would add another 176 KB. A two-pass render would avoid the buffer but double the render time.

**Change:**
- State the mechanism. For example: "`src/speech/synth.c` owns one static `float work[SPEECH_MAX_SAMPLES]` (176 KB). Steps 2–4 run in it, and step 5 converts it to `out`."
- Then update §8 and the memory figure in Non-Functional Requirements to 352 KB.
- Or specify an int32 buffer, or a fixed int16 pre-scale with headroom, and say how the echo avoids overflow.

### C2 — Major — AY's "two targets" cannot be stored in the `Phoneme` layout
**Lines:** 374–381, 386 (also 384, the "dip in loudness" on L)

**Problem:**
- `Phoneme` has one set of `f1..f3/bw1..bw3`, but AY "is shown as two targets, a start and an end".
- L's "dip in loudness" also needs a loudness that changes inside one phoneme, but the struct has a single `voice`.
- The implementer has to invent either a second target set or a split into two steps.

**Change:** pick one.
- (a) Add `f1_end, f2_end, f3_end` (0 = no internal glide), and say how they are interpolated (linearly over the step, after the entry glide).
- (b) Drop the claim and write FIREBALL as `F · AH · IY · ER · …` in the word list.

Do the same for the L dip: a `level_pct` on the step, or an envelope field.

### C3 — Major — Optional step fields have no default, and "unset" fails validation
**Lines:** 145 ("may override… may set a pitch target… and set a loudness"), 399–401, 406

**Problem:**
- Only `ms` has an "unset" value (`0`).
- `pitch_pct` and `level_pct` have no "not set" value. `speech_word_check` rejects a pitch outside 50–200 %, so a pitch left at zero fails. A `level_pct` left at zero passes but makes the step silent.
- The pitch a word starts at, before the first target, is not defined.

**Change:**
- Specify the defaults, for example: "`pitch_pct` 0 = hold the previous target, and the word starts at the first non-zero target or 100 %. `level_pct` 0 = 100 %."
- Or require every step to set both values, and remove "may" from line 145.

### C4 — Major — Rounding from ms to samples is unspecified, but the test checks exact length
**Lines:** 421–422, 425, 436–438, 440, 458

**Problem:**
- The length test expects "each word's length matches its timeline plus the echo tail, **to the sample**".
- Every duration is in ms and is scaled by whole-number percentages (`× 100 / speed`, `× stretch / 100`). The plan does not say:
  - the order of the operations;
  - whole-number or float maths;
  - rounding or truncating;
  - whether the conversion is per step or cumulative.
- It also does not say whether `closure_ms`, the 20 ms B rise, the 15 ms T burst and `VOICE_GLIDE_MS` scale with speed, or whether `closure_ms` is inside the step's length or added to it.

**Change:**
- Give one formula, for example `samples = (ms * 100 / speed) * SPEECH_RATE / 1000`, truncating, applied per step.
- List which durations scale with speed and which are fixed.
- Say that `closure_ms` is part of the step length and must be less than it.

### C5 — Major — The pitch glide rule contradicts the general glide rule
**Lines:** 122 ("Pitch and loudness change smoothly on every sample"), 425, 432

**Problem:**
- Line 425 says *every* target glides over `VOICE_GLIDE_MS`.
- Line 432 says pitch "glides between step targets", and line 400 says the target applies "at the end of the step", which suggests a glide over the whole step.
- Two readers will build different melodies.
- The plan also does not say whether "the end" of the fall (line 432) means the end of the last step or the end of the echo tail.

**Change:** state it, for example: "Pitch moves in a straight line from the previous step's target to this step's target across the whole step. The fall multiplier goes in a straight line from 100 % at sample 0 to (100 − fall) % at the last sample before the echo tail."

### C6 — Major — The buzz source and the buzz/hiss balance are not specified
**Lines:** 120, 433, 434–435

**Problem:**
- The plan does not give the width of the "narrow pulse".
- It does not say whether the sawtooth is naive or band-limited.
- It says the waveforms are "mixed by `VOICE_BUZZ_PCT`" but not whether that is a straight crossfade.
- It does not give the base loudness of the buzz or of the noise.
- The final scaling hides the overall level, but the buzz-to-hiss ratio decides how loud F and T are. That is the clarity risk the design itself names.

**Change:** specify, for example:
- "Sawtooth in [−1, 1), naive."
- "Pulse = +1 for the first 10 % of each period, else 0, with its average (DC) removed."
- "Buzz = saw × (100 − b)/100 + pulse × b/100."
- "Noise is uniform in [−1, 1) from xorshift32, seed `0x…`, reset at the start of every `speech_render` call."

Resetting the seed on every call is also what makes "same output" (line 457) hold. The plan currently only says "fixed seed".

### C7 — Major — What `PhonemeKind` does is undefined except for stops and silence
**Lines:** 373, 436–439

**Problem:**
- Rendering uses `kind` only for `PK_STOP` and `PK_SILENCE`.
- A reader cannot tell whether `PK_NASAL` (M), `PK_LIQUID` or `PK_FRICATIVE` change anything, for example a nasal dip in the sound or skipping the voiced path.
- The plan does not say which kind ER has, since the feature text lists R under liquid.
- It does not say which phonemes have head size applied to the presence filter or to `hiss_hz`.

**Change:**
- Add a line such as "kind affects rendering only for STOP and SILENCE; the other kinds are labels for the check and the test screen".
- Give ER's kind.
- Say whether head size scales `hiss_hz` and `SPEECH_PRESENCE_HZ`.

### C8 — Major — The Voice screen's A and B buttons cannot be built from the API as specified
**Lines:** 204–205, 489, 503, 551, 553

**Problem:**
- §6 says A "renders… and plays it (stopping anything playing first)" and B "plays it again without re-rendering".
- Item 77 says A calls `speech_set_voice` (only *if changed*), then `speech_say`.
- `speech_say` applies the rule table, so pressing A or B while the same word is still playing (including its echo tail of about 0.4 s) is **ignored**.
- The quiz has the same problem when the random word is the one still playing.
- B is not mapped to any API call.

**Change:**
- Either have the test screen call `speech_stop()` then `speech_say(w)`, and say so in item 77.
- Or add `speech_play_now(SpeechWord)` that bypasses the rule table.
- Map B explicitly.

### C9 — Major — The game font cannot draw the Voice screen's text
**Lines:** 90, 199, 546, 553

**Problem:**
- Item 77 says the screen draws text "with the game font".
- `main.c:17` says this font (X-Men) has "capitals A-Z, digits and space only".
- The planned labels ("Pitch", "Gap before BALL", "Head size") use lowercase. The score "9/10 M, 10/10 F" uses `/` and `,`. None of these will draw.

**Change:**
- Either use the system font (`/System/Fonts/Asheville-Sans-14-Bold.pft`, already loaded as a fallback in `main.c`) for this debug screen.
- Or require upper-case labels with no punctuation, such as `9 OF 10 M`.

Update CUJ 5 to match.

### C10 — Major — `SPEECH_NONE` is used but is not in the `SpeechWord` enum, and the `speech_decide` types are undefined
**Lines:** 396, 524

**Problem:**
- Item 68 generates `{ SPEECH_MULTIBALL, SPEECH_FIREBALL, SPEECH_WORD_COUNT }`.
- Item 76 uses `SPEECH_NONE` for "nothing playing" and "no word". It returns `ignore | start | cut_in` without naming that enum.
- The capsule-to-word table (line 498) also needs a "none" value.

**Change:**
- Add `SPEECH_NONE = -1`, or put it before the first word and say how `SPEECH_WORD_COUNT` and the buffer indexing change.
- Declare in `words.h`:
  ```c
  typedef enum { SPEECH_IGNORE, SPEECH_START, SPEECH_CUT_IN } SpeechAction;
  SpeechAction speech_decide(SpeechWord playing, SpeechWord incoming);
  ```

### C11 — Major — Player state through fades and natural ends is undefined
**Lines:** 173, 186, 188, 502–503, 505

**Problem:**
- (a) A third catch can arrive while one player is still fading (for example M, F, M within 2 frames). The plan does not say whether the "other" player is reused mid-fade, or whether the fading word counts as "playing".
- (b) The new player's volume is never reset to 1. A player faded to 0 earlier will start the next word silent.
- (c) "1 → 0.5 → 0 over 2 frames" does not say whether 0.5 is set on the cut-in frame or the next one, or when `stop` is called.
- (d) It does not say how a word that ends on its own (including the echo tail) clears "which word is playing". It could be an `isPlaying` check in `speech_frame` or something else. `speech_is_playing` has no caller in the plan.
- (e) It does not say which player a word starts on when both are idle.

**Change:** add a short state description, for example:
- "Fading player: on the cut-in frame set volume 0.5, the next frame 0, then stop."
- "A fading player is not 'playing'. If a cut-in needs the fading player, stop it at once."
- "Always `setVolume(1,1)` before `play`."
- "Each frame, `speech_frame` clears the current word when `isPlaying` returns 0."
- "Start on player A when both are idle."

### C12 — Major — Nothing checks the phoneme table, although Goal 8 says it is checked
**Lines:** 42 (Goal 8: "check every word's data (unknown phonemes, values out of range)"), 405–407, 456

**Problem:**
- `speech_word_check` only checks steps.
- Nothing checks `PHONEMES[]`: a width of 0, `f > 0.45·rate`, `closure_ms ≥ ms`, or a STOP without `closure_ms`.
- Goal 8 says the tests cover a new phoneme entry.

**Change:** add `bool speech_phoneme_check(const Phoneme* p, const char** reason)` with explicit ranges, and a test that runs it over every entry.

### C13 — Major — Thresholds the tests need are missing
**Lines:** 461, 464, 407

**Problem:**
- "RMS is above a floor" gives no value.
- "within the int16 range" is always true for `int16_t` output, so the check tests nothing. It probably means "no NaN/Inf and no clipping before the clamp".
- `speech_word_check`'s reason must "name the step", but it returns `const char**` and never says who owns a formatted string.
- Unlike `level_check`, it has no error struct, and it is never given the word name.

**Change:**
- Give the RMS floor (for example ≥ 2000).
- Restate the extremes test as "no non-finite in-between values; peak still equals `SPEECH_PEAK ± 1`".
- Either use a `SpeechWordError { int step; const char* reason; }` struct like `LevelError`, or say the reason is a static string and the step index is returned separately.

### C14 — Major — The quiz and the crank's fine step are not specified
**Lines:** 90, 203, 206, 548, 553

**Problem:** on the Quiz row, the plan does not say:
- whether left/right answers are accepted before a word has played, or more than once per play;
- whether the quiz ends at 10 rounds per word;
- whether "9/10" counts rounds per *played* word or per answer;
- whether the screen shows the right answer after each guess.

Also, "the crank changes it in fine steps", but item 66's table gives only one step size. The fine step size, and what the crank does on the Word, Preset and Quiz rows, are undefined.

**Change:**
- Define the quiz's steps: play → wait for one answer → score → next.
- Define when it stops and what the score counts.
- Give a fine step (for example 1 unit per 15° of crank), and say the crank is ignored on the Word, Preset and Quiz rows.

---

### C15 — Nit — The voice setting lists disagree in three places
**Lines:** 159 vs 355–368, 199 vs 550

- §2 lists "echo repeats" as a setting, but item 66 has no such constant; item 69 instead fixes the tail at 3 × delay.
- The §6 row list leaves out Glide, but item 77 says the rows follow item 66's table, which includes `VOICE_GLIDE_MS`.

**Change:** remove "echo repeats" from §2 (or add `VOICE_ECHO_REPEATS` 3). Add Glide to the §6 row list.

### C16 — Nit — The Robot preset leaves its other fields unspecified
**Line:** 418

The plan does not say whether Robot's unlisted fields come from Announcer or stay at their current values.

**Change:** "Robot = Announcer defaults with these overrides."

### C17 — Nit — The "`#define` form" example is not in `#define` form
**Lines:** 207, 552; CUJ 4 line 84 (prints "on A")

- The example `VOICE_PITCH_HZ 115, VOICE_SPEED_PCT 80, …` is a comma list, not `#define` lines.
- CUJ 4 says the values print on A, but §6 and item 77 say "after every change".

**Change:** give the exact line format, and make CUJ 4 match.

### C18 — Nit — The `main.c` wiring for the Voice screen is incomplete
**Line:** 564

- `debug_frame_end(const Game*, const GameInput*)` needs an input value, but reading input is skipped.
- `drawFPS` is not mentioned.
- The plan does not say whether to call `input_discard_next_crank()` when the screen closes. The screen calls `getCrankChange` itself, so it is probably harmless, but say so.
- It does not say whether `kEventPause` still runs while the Voice screen is open. It does, so `speech_stop` cuts test playback. That is fine, but worth stating.

**Change:** say "pass `&game` and a zeroed `GameInput`". State the `drawFPS` behaviour, and whether to discard the crank on close.

### C19 — Nit — The `CONVENTIONS.md` rule 2 change is lost between §10 and item 72
**Lines:** 237 vs 468–471

§10 says rule 2 gains `newSampleFromData` and `newPlayer`. Item 72 (the actual edit) lists only rule 12 and a new rule 15.

**Change:** add the rule 2 change to item 72.

### C20 — Nit — Makefile and tool details are incomplete
**Lines:** 448–452

- The plan does not give the `speech-wav` binary's path, its entry in `.PHONY`, or the letter case of `<word>-<preset>` in file names.
- "Default voice and each preset" renders Announcer twice.

**Change:** give the target's recipe in one line. Render the presets only.

### C21 — Nit — The `newSampleFromData` length unit is unclear
**Line:** 495

The plan says "`SPEECH_MAX_SAMPLES` long", but the SDK parameter is a byte count.

**Change:** "byte count `SPEECH_MAX_SAMPLES * 2`, `kSound16bitMono`".

---

## Feature spec (1–323)

### F1 — Nit — "the same choice the banner makes" is not true
**Line:** 180

- `fx_frame` (src/platform/fx.c lines 311–316) shows the last caught capsule of *any* kind, including U and L.
- Speech keeps the last catch *that has a word*. If an F and a U are caught in the same frame, the banner shows UNSTOPPABLE and the voice says FIREBALL.

**Change:** "Keeps the last catch that has a word. The banner shows the last catch of any kind, so with F and U in one frame they differ (accepted)."

Also, the Stress check on line 189 is not "the same check `fx_frame` makes". `fx_frame` uses `settings.stress` only to keep the particle pool full; it does not return early.

### F2 — Nit — Goal 5, §8 and M13 give different frame-time pass rules
**Lines:** 39, 217, 588–589

§8 adds "the longest frame within 0.5 ms of the Stress result" for the normal game with the overlay. Goal 5 and the M13 pass list only require "no dropped frames" for that run.

**Change:** pick one rule and use it in all three places.

### F3 — Nit — A multiball catch at the ball cap is not mentioned
**Lines:** 62–66, 177–180

- The brief (§6) says a multiball catch at the 9-ball cap still speaks. The design does not say so.
- The core still emits `EVENT_CAPSULE_CAUGHT` at the cap (`game.c` line 165), so it will speak, but a reader cannot tell this is intended.

**Change:** add one line to §5 or CUJ 1.

### F4 — Nit — Terms used before they are defined
- "Stress", "Overlay" and "Fast start" (lines 39, 53, 195) are debug modes that are never defined here. Add one line, for example "Stress: a debug mode that keeps the game at its busiest load; see tegel.md §12".
- "SAM" (line 144) is explained only at line 264.
- "one audio buffer, about 12 ms" (line 37) is not explained.
- "Klatt's design" (line 118) has no reference until line 144.

**Change:** add a short definition or a forward link for each.

### F5 — Nit — Echo delay and start-up time figures disagree
- The echo delay is "about 120 ms" at line 125, but `VOICE_ECHO_MS` is 130 (line 367).
- Start-up is "30–50 ms per word" at line 169, against "about 0.1 s for both" at line 218.

**Change:** make the numbers agree, or drop the rough ones.

### F6 — Nit — The milestone numbering is confusing
**Line:** 326

M11–M13 run *before* M10. This is stated once and is easy to miss.

**Change:** repeat it in the M11 heading, or in CLAUDE.md's milestone note: "(runs before M10 Laser)".

---

## Summary by severity

- **Blocker:** none.
- **Major (14):** C1–C14.
- **Nit (13):** C15–C21, F1–F6.

The most important fixes for someone rebuilding this from the doc:
- C1: the working buffer and memory.
- C2, C3: the data layout and step defaults.
- C8, C9: the Voice screen cannot work as written.
- C10, C11: the `speech_decide` types and player state.
