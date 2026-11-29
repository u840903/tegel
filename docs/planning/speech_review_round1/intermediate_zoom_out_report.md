# Stage 8: Intermediate Zoom Out review of `docs/designs/speech.md`

**Target:** docs/designs/speech.md (1–595; spec 1–323, plan 324–595). It has not been edited since Stage 5.
**Reviewer:** egm-zoom-out, with zoom-out-standard.md.
**It read:** the three earlier reports (zoom_out_report.md, comprehension_report.md, critic_report.md), speech_brief.md, CONVENTIONS.md, src/platform/main.c, menu.c, debug.c, text.h, render.c, and the SDK's pd_api_sound.h.

**Spot-checked by the parent:**
- I2: `src/platform/debug.c:19` loads `Roobert-10-Bold`.
- I5: `updateAndDrawSprites` is called only at `src/platform/render.c:569`.
- I6: `debug_skip_frame_timing()` is used at `src/platform/main.c:88`.

All three hold.

## Verdict

**Approve with changes. No Blockers, 4 Majors, 3 Nits.**

The core architecture is still right:
- the words are rendered at start-up;
- `src/speech/` is plain C;
- speech listens to `EVENT_CAPSULE_CAUGHT`;
- the core is not touched.

The earlier stages found real problems. But if every fix they propose is applied, the playback layer and the Voice screen get bigger: a second player with a fade state machine, a decision enum, a scored quiz, crank fine steps, presets, a new debug mode, a phoneme-check API and extra struct fields. Most of the earlier playback and test-screen Majors go away if those two parts are made **smaller**, not specified in more detail.

---

## Majors

### I1 — Major — Make the playback layer smaller: one player, one rule, fade only if a click is heard
**Lines:** 108–113, 173, 181–188, 227, 486–510, 514, 524

**What is wrong:**
- Two players, a 2-frame volume fade, remembered "which word on which player" state, and `speech_say` + `speech_decide` + `speech_is_playing` add up to a small state machine.
- Every earlier stage found a hole in it:
  - Z1/C8: the screen's A and B buttons are ignored.
  - Z2/M11: the fade may click.
  - Z3: the rule lives in three places.
  - Z4/C11: the remembered state goes stale, and the fade has unhandled edge cases.
  - C10: the types are undefined.
  - Z6: `speech_is_playing` has no caller.
- The proposed fixes add even more: channels with envelopes, a `SpeechAction` enum, volume resets, and rules for reusing a player mid-fade.
- The brief records the cut-in fade as "proposed to the author; to be confirmed by ear" (decision 3). Nobody has heard a click yet.

**Suggested change:**
- **API:** `speech_init`, `speech_frame(game, events)`, `speech_play(w)`, `speech_stop`, `speech_set_voice`.
  - `speech_play(w)` stops the player, sets the sample and play range, and plays `w` from the start.
  - Drop `speech_say` and `speech_is_playing`.
- **One `SamplePlayer`, plus `current_word`.**
- **`speech_frame`:**
  - `w` = the last catch this frame that has a word.
  - If there is none, return.
  - If `w == current_word` and `isPlaying` is true, return: the word plays on.
  - Otherwise call `speech_play(w)`.
  - "Playing" always comes from `isPlaying`, never from remembered state, so Z4 cannot happen.
- **The Voice screen** calls `speech_play` directly, so A and B always play. There is no fade left to step (fixes Z1/C8).
- **The rule** is one condition in one place (fixes Z3, C10, C11). A pure Mac-tested helper is optional. If kept, it should cover the capsule-to-word mapping and the "last catch with a word" choice, because those are the parts that can actually be wrong.
- **Cut-in:** a plain stop-and-play at first. The M12 device exam asks "Does an F catch during MULTIBALL click?" If it does, the fallback named now is either:
  - a second player whose volume is lowered over a few frames (the current design); or
  - one `SoundChannel` per player with a volume envelope. `setVolumeModulator` exists on `SoundChannel` at pd_api_sound.h:574.
- **This changes the author's decision 3** from "fade" to "fade only if needed". **It needs the author's OK.**
- Update §4 (line 173), §5's fade bullet (line 188), the Risks click row (line 227), items 73, 74 (`SPEECH_FADE_FRAMES`) and 76.

### I2 — Major — The Voice screen does more than tuning needs
**Lines:** 84, 86–90, 196–207, 418, 479, 541–553

**What is wrong:**
- **The scored quiz is a small sub-application.** It needs answer input, a score per word, round counting and its own random generator. C14 found five undefined behaviours in it, Z9 a third xorshift, and M4 a 50 % guessing floor.
- **Crank "fine steps"** have no step size, and the table's steps are already small. The crank also brings crank-discard handling (Z8, C18).
- **The Preset row and the Robot preset** reopen a choice the author already made: the brief's decision 2 picked the announcer. The M11 exam even asks "Which preset do you like best?"
- **C9 (the game font has no lowercase letters)** gets two proposed fixes, but `src/platform/debug.c:19` already loads a small system font (`Roobert-10-Bold`) for the overlay, and `text.h` already builds lines of whole numbers.

**Suggested change:**
- **Replace the scored quiz with a hidden word.** The Word row gets a third value, `?`. A plays a random word (`rand()` seeded from the clock is enough in this debug-only file) and the screen shows `?`. B reveals which word it was. The author keeps the tally: 10 rounds per word.
- **Drop the crank.** Left and right step through item 66's ranges.
- **Drop `voice_preset`, `PRESET_ROBOT` and the Preset row.** `speech-wav` renders the default voice only. Remove the preset question from the M11 exam.
- **Draw with the debug overlay's small font,** and build the text with `text_append` / `text_append_int`.
- **Say that the rows show every value,** so the printed console line is a convenience. That matters on the device, where the console needs the Simulator connected.
- **This removes a preset the brief offered. It needs the author's OK.**

### I3 — Major — One table of voice settings, instead of three lists that drift
**Lines:** 149–160, 199, 355–368, 414, 464, 550–552

**What is wrong:**
- The list of settings, their ranges and steps exists in prose (§2), in §6, in item 66's table, and implicitly in the test screen and the extremes test (item 71).
- Three stages found the copies already disagree (Z11, C15, M5).
- Aligning the doc lists treats only the symptom, because the copies also live in code.

**Suggested change:**
- In `src/speech/synth.c`, add one constant table with one row per setting: plain label, `config.h` default, minimum, maximum, step, and which `Voice` field it sets.
- Use it everywhere:
  - `voice_default` fills from it;
  - the Voice screen draws one row per entry, in table order;
  - the printed line goes through it;
  - the extremes test iterates it.
- The defaults stay `#define`s in `config.h` (rule 7). The table only refers to them.
- In the doc, item 66's table becomes the one list, and §2 and §6 point to it.

### I4 — Major — Keep the milestone order, but move the device checks forward and tune on the device
**Lines:** 21, 326, 473–480, 528–534, 576–590

**What is wrong:**
- **The order M11 → M12 → M13 is fine.** M11 is cheap and isolated. M12's hook-up is low risk, and nothing is wasted if the voice changes later.
- **The problem is where the three named risks get answered:**
  - device clarity is first heard in M13 (Z5 agrees);
  - frame cost is measured only with a silent Stress plus a normal game (M1, M2);
  - echo clarity (M3) has no decision point.
- **There are two tuning rounds on Mac speakers:** `speech-wav` (M11) and the Simulator Voice screen (M13). Line 30 says Mac speakers mislead, and the brief §8 says the test screen works on the device too.

**Suggested change:**
- **M12 exam, on the device (`make install DEBUG=1`), with the M11 default voice:**
  - Can you tell the two words apart?
  - Does an F catch during MULTIBALL click? This decides the fallback in I1.
  - **One-off frame-cost run:** a local, uncommitted build with the Stress early-return removed in `speech_frame`. Run 120 s of Stress with words cutting in, against a fresh silent Stress baseline on the same commit (M1). Record the result in the exam notes.
- **M13:** tune on the device with the Voice screen. Use the Simulator only to check that the screen works.
- **Echo:** run 10 blind rounds at the tuned echo and 10 at Echo 0. If the dry voice scores better, lower the echo. This is how M3 gets decided.

---

## Nits

### I5 — Nit — Z8's overlay concern does not apply
**Lines:** 557–564

- `debug_set_overlay(true)` only toggles a sprite.
- Sprites are drawn only by `updateAndDrawSprites` in `render_sync` (`render.c:569`), and item 79 skips that while the Voice screen is open.
- With I2 (no crank), the crank discard is not needed either.

What remains is C18's point: item 79 should say in one line to pass `&game` and a zeroed `GameInput` to `debug_frame_end`.

### I6 — Nit — Re-rendering on the screen runs inside frame timing
**Lines:** 506–510, 564

On the device, `speech_set_voice` takes about 100 ms (line 218), so each re-render shows up as dropped frames in the debug counters. Call `debug_skip_frame_timing()` after a re-render, as `save_on_game_end` already does (`main.c:88`).

### I7 — Nit — The working buffer (C1) can be shared
**Lines:** 167, 219, 312, 419

- Keep C1's fix minimal: one static `float work[SPEECH_MAX_SAMPLES]` in `synth.c`, used by both words in turn, because rendering is sequential.
- State 352 KB in §8 and the NFR.
- No int32 or headroom scheme.

---

## Proposed fixes to accept / shrink / reject (earlier Majors)

| ID | Decision | Reason |
|---|---|---|
| Z1 / C8 | Accept, through I1 | `speech_play` bypasses the rule; drop `speech_say`. |
| Z2 / M11 | Shrink | No channels or envelopes now. Hard cut first, a click check on the device in M12, and the fallback named in the doc. |
| Z3 | Shrink | The rule is one condition in `speech_frame`. No `rule.c`. The tested helper is optional and covers the mapping and the "last catch" choice. |
| Z4 / C11 | Accept Z4's `isPlaying` fix; most of C11 goes away | With one player there is no mid-fade reuse, no volume reset and no choice of start player. Don't use `setFinishCallback` (it runs on the audio side). |
| Z5 | Accept and extend | See I4. |
| C1 | Accept | See I7. |
| C2 | Accept option (b) | Write AY as AH · IY steps; make the L dip a step `level_pct`. No new `Phoneme` fields. |
| C3 | Accept, simplest form | Every step sets `pitch_pct` and `level_pct`. No "unset" values. Only about 14 steps exist. |
| C4, C5, C7 | Accept | One formula or one sentence each. |
| C6 | Shrink | Specify the noise seed reset per call and the straight-line buzz mix. Pulse width is one `config.h` constant. Don't specify waveforms in full. |
| C9 | Accept the problem, different fix | Reuse debug.c's small font. |
| C10 | Shrink | Add `SPEECH_NONE`. No `SpeechAction` enum. |
| C12 | Shrink | A test-only loop over `PHONEMES[]` with ranges. No public check function. |
| C13 | Accept, simplest form | Set an RMS floor, drop the int16-range assertion. The reason is a static string plus a step index; no error struct. |
| C14 | Replace | The hidden-word `?` approach; no crank. |
| M1 | Accept | A fresh baseline before M12. |
| M2 | Shrink | No permanent "Stress + voice" mode. A one-off measurement in M12; fix line 113's wording. |
| M3 | Shrink to (b) | Keep the echo across the whole word, correct line 125, decide on the device with the Echo 0 comparison. Reject (a). |
| M4 | Shrink | Goal 1 becomes "told apart without the banner"; in play the banner always names the word. Reject foil words. A second listener is optional. |
| M5 | Accept, through I3 | |
| M6, M7, M9, M10 | Accept | Wording only. |
| M8 | Shrink | A one-line security row, and CUT shown on the Voice screen. Per-word cost becomes one line in Future Improvements. |
| Z7 (Nit) | Agree | Drop `VOICE_VOLUME_PCT`. |
| Z8 (Nit) | Partly disagree | See I5. |

## Needs the author's decision

Two changes reverse choices the author already made in the speech brief. They should not be applied without the author's OK:
1. **I1:** no fade at first (a hard cut), with the fade added only if a click is heard on the device.
2. **I2:** remove the Robot preset and the scored quiz, and replace the quiz with a hidden word that the author scores.
