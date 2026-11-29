# Stage 5: Zoom Out review of `docs/designs/speech.md`

**Target:** docs/designs/speech.md (lines 1–595; FeatureRange 1..323, DetailedRange 324..595)
**Reviewer:** egm-zoom-out, with zoom-out-standard.md. No extra context; it read the files the design links to or names.
**Context it read:** docs/planning/speech_brief.md, CONVENTIONS.md, src/platform/main.c, src/platform/menu.c, src/platform/debug.h, src/platform/fx.c, src/core/types.h, Makefile, the D7 entries in docs/planning/concepts_brief.md and docs/designs/tegel.md, and the SDK header `C_API/pd_api/pd_api_sound.h`.

## Verdict

**Approve with changes. No Blockers; 5 Majors.**

The objective and the reasons for it are clear. The design adds a listener on the existing `EVENT_CAPSULE_CAUGHT`, which is what D7 planned ("adding sound later means adding a listener"). It leaves the core alone and keeps the existing core/platform split. Rendering at start-up is the simplest engine that meets the frame-budget limit, and the rejected alternatives are argued well.

The problems are in the playback layer:
- The rule table is described in three places.
- The fade depends on an SDK behaviour nobody has checked.
- The Voice test screen does not fit the playback API.
- The biggest risk, whether the words are clear on the device speaker, is first tested at the very end.

---

## Majors

### Z1 — Major — The Voice screen conflicts with `speech_say` and with skipping `speech_frame`
**Lines:** 204–205, 489, 503, 551, 564

**What is wrong:**
- §6 says A "renders the word … and plays it (stopping anything playing first)", and B "plays it again".
- Item 77 makes A call `speech_set_voice` only if a value changed, then `speech_say`.
- Item 73 says `speech_say` "applies the same rule table: a repeat is ignored". So pressing A or B while the same word is still playing (2 s of word plus echo tail) does nothing. That breaks the tune-by-ear loop and the quiz replay.
- A different word (switching the Word row, or a quiz pick) starts a fade. But item 79 skips "speech triggers" while the screen is active, so `speech_frame` never steps the fade. The old player stays at full volume and overlaps the new word.

The game rule (ignore repeats, cross-fade) and a plain "play this now" are mixed into one call.

**Suggested change:**
- Split the API in item 73:
  - `speech_play(SpeechWord w)`: stop both players, then play `w`. Only the test screen and the quiz use it.
  - The rule table is applied only inside `speech_frame`.
- Drop `speech_say`, or make it private.
- State in item 77 that A and B call `speech_play`.

### Z2 — Major — The fade uses the stepped-volume method the design itself rejected as a "zipper"
**Lines:** 188, 227, 502

**What is wrong:**
- The cut-in fade sets the old player's volume 1 → 0.5 → 0, once per game frame (20 ms apart). Each step is an instant gain change on a loud signal. That is a likely click: the same zipper argument the design uses to reject the SDK filters (line 250).
- In SDK 3.1.2, `playdate_sound_sampleplayer` has only `setVolume`. `fadeVolume` exists only on `FilePlayer` (pd_api_sound.h lines 83, 117). Whether `setVolume` is smoothed is undocumented.
- The stated fallback, "make it longer", still gives a stepped fade. It makes each step smaller but does not remove them.

**Suggested change:**
- Name the unknown in Risks: "`SamplePlayer.setVolume` may not be smoothed."
- Add a specific check to the M12 author exam: an F catch during MULTIBALL, listened to on the device.
- Name the structural fallback now: give each player its own `SoundChannel` (`channel->addSource`) and drive its volume from an envelope (`setVolumeModulator`), so the audio side does a smooth ramp.
- Or state plainly that a hard `stop()` is acceptable if no click is heard. That would also remove the need for two players.

### Z3 — Major — The rule table has three homes, and its testable form sits in the wrong file and milestone item
**Lines:** 109, 181–186, 501, 503, 524

**What is wrong:**
- §5, item 73 `speech_frame` and item 73 `speech_say` each "apply the rule table".
- Item 76, filed under "Tests", quietly creates production code: `speech_decide` in `src/speech/words.c`.
- `words.c` is described as word data. Playback policy does not belong there.
- Nothing says `speech_frame` calls `speech_decide`, so the tested function and the code that ships can drift apart.

**Suggested change:**
- Define `speech_decide(playing, new) → ignore | start | cut_in` once, in item 73's scope.
- Put it in its own small plain-C file (for example `src/speech/rule.c`), or in `src/platform/speech.c` with a header-visible pure helper the Mac tests can link.
- State that `speech_frame` is a thin wrapper: pick the last catch, map kind to word, call `speech_decide`, act on the result.
- Make item 76 tests only.
- Update the §2 architecture diagram (line 109) to name it.

### Z4 — Major — The "playing word" state can go stale, so later repeats would be ignored silently
**Lines:** 186, 190, 502, 504–505

**What is wrong:**
- `speech_frame` "keeps which word is playing on which player".
- The plan never says when that state clears:
  - when the word ends on its own;
  - after `speech_stop` on `kEventPause`;
  - after `speech_set_voice`.
- If it is not cleared, every later MULTIBALL catch hits the "same word → ignore" cell, and the game goes silent for that word for good.

**Suggested change:**
- Specify that the `playing` input to the rule comes from `isPlaying` on the active player each frame, not from a remembered value.
- Or specify that the state is cleared on stop, on re-render and when the play range ends (`setFinishCallback`).
- Add a Mac test of `speech_decide` with `SPEECH_NONE` after a stop.

### Z5 — Major — The biggest risk (clarity on the device speaker) is first tested at the end
**Lines:** 30, 57, 326, 475–480, 528–534, 579–590

**What is wrong:**
- Open Question 1 and Goal 1 both depend on the device speaker.
- The brief's order of work (speech_brief.md §10) began with plumbing: a buzz plays on a catch, and its cost is measured.
- In this plan:
  - M11 is judged on Mac speakers.
  - M12's exam is Simulator-only.
  - The first device listen is in M13, after a Simulator tuning round that the design itself warns may not carry over (line 30).
- If the low announcer voice blurs on the device, the Simulator tuning is wasted.

**Suggested change:** add a device check to the M12 exam (`make install`), using the M11 default voice:
- catch M and F;
- "Can you tell the words apart on the device speaker?";
- one overlay run while words play.

Then M13's Simulator tuning starts from what the device can actually carry.

---

## Nits

### Z6 — Nit — `speech_is_playing` has no caller
**Lines:** 491, 505

Nothing in the plan calls it. Remove it (YAGNI). If Z4 is solved with `isPlaying`, that check is internal to `speech.c`.

### Z7 — Nit — `VOICE_VOLUME_PCT` is speculative
**Lines:** 160, 199, 368, 442, 462

- Every word is already normalised to −1 dB.
- The player has its own volume.
- Balance with effects and music is an explicit Non-Goal (line 46).
- A render-time volume setting adds a control, a test ("volume 0 gives all zeros") and a scaling term for no current need.

Drop it now. Add it when sound effects arrive.

### Z8 — Nit — Choosing "Voice" in the Debug menu turns the overlay on, which the plan doesn't mention
**Lines:** 557–558, 564

- `on_debug` in src/platform/menu.c calls `debug_set_overlay(mode != DEBUG_NORMAL)`, so Voice would draw the overlay over the test screen through `debug_frame_end`.
- `debug_frame_end` also takes `(game, input)`, but input is not read on that path.

Item 78 should say whether Voice shows the overlay. When the screen closes, call `input_discard_next_crank()`, as `kEventResume` already does, so cranking on the test screen doesn't move the paddle.

### Z9 — Nit — A third private xorshift
**Lines:** 435, 553

- `fx.c` already has one.
- The synth needs its own for determinism, which is justified.
- The debug-only quiz does not need a third. `rand()` seeded from the clock is enough in a debug-only file, or the quiz can reuse the synth's generator with its own state.

### Z10 — Nit — Wrong claim about `fx_frame`
**Line:** 189

"The same check `fx_frame` makes" is wrong. `fx_frame` does not return early in Stress; it only passes `stress` to `update_particles` (fx.c line 272). Reword to "`speech_frame` returns at once while `game->settings.stress` is on".

### Z11 — Nit — Glide is missing from the §6 control list
**Lines:** 199 vs 361, 550

§6 lists 11 settings and leaves out Glide. Item 77 uses "the order of item 66's table", which includes `VOICE_GLIDE_MS`. Add Glide to §6, or drop it from the screen.

### Z12 — Nit — The normal-game pass rule differs between sections
**Lines:** 39, 217, 589

§8 adds "longest frame within 0.5 ms of the Stress result" for the normal game. Goal 5 and the M13 pass list only "no dropped frames". Pick one.

### Z13 — Nit — The CONVENTIONS rule 12 edit changes nothing
**Lines:** 237, 470

Rule 12 already reads "No trig in `src/core/`". The doc change can be reduced to the new rule 15 plus the rule 2 additions.

### Z14 — Nit — The Feature spec drops into implementation names
**Lines:** 122, 188–189

The spec (§1, §5) names `SPEECH_FADE_FRAMES`, `game->settings.stress` and the 64-sample block. These belong in the Detailed Implementation Plan, where they already appear (items 66, 73, 74). In the spec, describe the behaviour only: "a short fade", "silent in Stress", "filters updated every few milliseconds".

### Z15 — Nit — The word check doesn't actually follow `level_check`
**Lines:** 405–407

"Works like `level_check`" is not true of the signature: `level_check` reports through a `LevelError*`, while `speech_word_check` uses `const char** reason`. Either use the same error-struct pattern, or drop the comparison.

---

## What the design gets right

- It reuses `EVENT_CAPSULE_CAUGHT` and the banner's "last catch wins" choice.
- The core is not changed, and replays are unaffected.
- `src/speech/` mirrors the existing plain-C, Mac-tested split.
- The build reuses `SRC = $(wildcard src/*/*.c)`.
- It uses the SDK sample player instead of an audio callback.
- Its two-player use of `newSampleFromData` and `setPlayRange` relies only on functions that exist in the SDK 3.1.2 header.
