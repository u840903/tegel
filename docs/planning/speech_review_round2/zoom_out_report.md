# Round 2, Stage 5: Zoom Out review of `docs/designs/speech.md`

**Target:** docs/designs/speech.md, lines 1–646 (spec 1–323, plan 324–646), as revised after round 1.
**Reviewer:** egm-zoom-out, with zoom-out-standard.md. No extra context. It did not read the round-1 reports.
**It read:** speech_brief.md, CONVENTIONS.md, src/platform/main.c, menu.c, debug.h, debug.c, fx.c, text.h, src/core/types.h, level.h/.c, Makefile, the SDK's pd_api.h and pd_api_sound.h, and the audio passages in tegel.md and powerups.md.

## Verdict

**Pass, with one Major and eight Nits. No Blockers.**

The design fixes the real problem. Within the author's limits, it is about as simple as it can be:
- words are rendered at start-up and played with the SDK sample player;
- there is no audio-thread code;
- the core does not change;
- it uses the catch events that tegel.md set up for this purpose.

Every SDK call it names exists (`newSampleFromData`, `newPlayer`, `setPlayRange`, `isPlaying`, `kEventLock`). It reuses the existing text helpers, the debug font, `debug_skip_frame_timing`, the `LevelError` pattern and the Debug menu. Nothing is built for imagined future needs. The problems are in the frame-time test, plus a few placement and consistency points.

---

## Z1 — Major — The Goal 5 frame-time test will probably fail on noise, and one of its runs measures nothing
**Lines:** 40–44, 577–585, 635, 640

**What is wrong:**
- The bar compares the single longest frame of two separate 120 s runs: "baseline + 0.5 ms". The longest of about 6,000 frames is the noisiest number there is. It can change by more than 0.5 ms between two runs of the same code.
- A false fail would set off the fallbacks (a lower sample rate, or shipping with speech off) for no reason.
- The "Stress with speech built in (silent)" run measures a `speech_frame` that returns on its first line. It can show nothing the baseline doesn't, and it costs the author another 120 s on the device.
- The "words playing" run needs a one-off, uncommitted build. That works, but it is improvised.

**Suggested change:**
- Drop the silent-Stress run. Keep the baseline and the "words playing" run.
- Make the bar hold up against noise. Either:
  - 0 dropped frames, and the longest frame within baseline + 0.5 ms, with both runs repeated once if it is over; or
  - an average or 99th-percentile frame time, if the overlay can report one.
- Run the baseline twice. If the two runs differ by more than 0.5 ms, the bar widens to that difference.

## Z2 — Nit — The "capsule-to-word table" is a function, and the game rule sits in the word-data file
**Lines:** 47, 105, 163, 533–537

- Goal 8 and §5 promise "a line in the capsule-to-word table". Item 73 instead defines `speech_word_for_power(int)` with no table, so adding UNSTOPPABLE later means editing code, not data.
- The rule functions go into `words.c`, which then has to include `core/types.h`. That ties the word data to the game's event types.

**Fix:**
- Add `static const SpeechWord WORD_FOR_POWER[POWER_KIND_COUNT]`, and have the function check the range and look the kind up in it.
- Put the table, `speech_pick` and `speech_should_play` in their own file, for example `src/speech/announce.c`. Then only that file includes `core/types.h`, and `words.c` stays pure data.

## Z3 — Nit — `speech_word_check` and `WordError` exist only for the tests
**Lines:** 406–407, 504

Nothing in the game calls `speech_word_check`. The words are compiled-in constants, unlike the level data that `level_check` guards.

**Fix:** check the words directly in `tests/test_speech.c`, as the phoneme checks already are, and drop the function from `words.h`. Or say explicitly that it is only for the tests.

## Z4 — Nit — A third random-number generator
**Lines:** 475, 601

- `fx.c` already has an xorshift32 with the seed `0x9E3779B9u`.
- The synthesizer adds a second one with the same seed. That is defensible, because `src/speech` can't use platform code.
- The Voice screen then adds a third, `rand()`/`srand()`, just to choose between two words.

**Fix:** use `getCurrentTimeMilliseconds() & 1` for the hidden word, and drop `rand`/`srand`.

## Z5 — Nit — Two levels of fallback for a click that may never happen, and the cheapest fallback is missing
**Lines:** 173, 208, 274–279

- The fallback describes two players with a stepped fade, then per-player channels with `setVolumeModulator`.
- `SPEECH_FADE_FRAMES` is named but is not in item 66.
- The cheapest fallback is missing: if a cut-in clicks, don't cut in. The playing word finishes, the new catch is ignored, and the banner still names it.

**Fix:**
- First fallback: "a different word doesn't cut in; it is ignored while a word plays".
- Second fallback: the two-player fade, in one sentence.
- Drop the channel-envelope level until it is needed.

## Z6 — Nit — Wrong goal number for "clarity wins"
**Lines:** 65, 206 (compare 37, 251)

"Clarity wins (Goal 2)" should be "(Goal 1)". Line 251 has it right.

## Z7 — Nit — The spec relies on the plan to say what can be tuned
**Lines:** 46, 147, 183

Goal 7, §2 and §6 point to "item 69's table". Someone reading only the spec can't see which controls the author will have.

**Fix:** name the 11 controls in one line in §2. Keep the ranges and defines in item 69.

## Z8 — Nit — Rendering at build time is not listed as an alternative
**Lines:** 224–307

A reader will ask why `make speech-wav`'s code isn't run at build time to produce a C array. That would remove the start-up render, the 264 KB float buffer and Goal 6.

**Fix:** add an entry: "Rejected: the Voice screen needs rendering at run time anyway, and a generated sample array is too close to shipped audio, which the brief rules out."

## Z9 — Nit — SDK-call details in the feature spec
**Lines:** 153, 172

- §3 gives the "don't free" flag and the play range.
- §5 says `isPlaying` is "asked every frame, never remembered".

Item 74 already says both.

**Fix:** in the spec, describe the behaviour only: "each word's buffer is wrapped once as an SDK sample and rewritten in place; nothing is allocated after start-up" and "a word that has ended can always be spoken again".

---

## Checked and found sound

- The objective, the motivation and the partial reversal of D7 are clear.
- The design follows the brief's decisions.
- The connection to the Playdate is in `src/platform/speech.c`, the core is untouched, and replays and the save format are unaffected.
- `cosf` and `expf` stay out of the core.
- The `speech-wav` target follows the existing `tools/replay` pattern, and the new allocation scan fits the existing `test` check.
- About 530 KB of static buffers out of 16 MB is acceptable, and fixed 3 s buffers are simpler than buffers sized to each word.
