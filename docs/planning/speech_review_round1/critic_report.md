# Stage 7: Critic Review of `docs/designs/speech.md` (feature spec, lines 1–323)

**Reviewers:**
- egm-design (design critic), using feature-spec-standard.md.
- egm-structural, using feature-spec-standard.md.
- egm-style, using its persona rules.

**Context:** no extra files were given. The reviewers read files the design names: speech_brief.md, CONVENTIONS.md, CLAUDE.md, tegel.md, powerups.md, src/platform/main.c, fx.c, menu.c and src/core/game.c. The design critic did not have the SDK headers.

**Checked by the parent:** D3 holds. Line 125 says the echo is added "after the word", but item 69 step 3 (line 440) runs `out[i] += out[i − delay] × pct` over the whole buffer, so the echo plays underneath the word from about 130 ms in.

## Verdict

**No Blockers. 11 Majors after merging duplicates, plus Nits.**

The spec has every section the standard requires. The headings nest correctly, and the main choices are justified with rejected alternatives. The weak points are:
- **Measurement.** Goal 5's baseline is out of date. The frame-cost check never meets the worst frame. The quiz tests telling the two words apart, not understanding them.
- **One design clash.** The echo fills the silences that clarity depends on.
- **Inconsistencies.** The setting lists, pass bars and rule-table headers disagree between sections.

Findings that repeat earlier stages are marked with the earlier ID (Z = zoom out, C/F = comprehension).

---

## Majors

### M1 — The frame-time baseline (20.8 ms) is out of date
*Source: D1. Lines 31, 39, 216, 259.*

- 20.8 ms was measured before the power-ups (CLAUDE.md, 2026-11-28).
- Since then Stress gained burning, exploding and Unstoppable balls, paddle flames and banners.
- Device Stress after M8 did not record its longest frame. Device Stress after M9 has not been run.
- So Goal 5 can fail, or use up its 0.5 ms margin, for reasons that have nothing to do with speech.

**Fix:**
- Measure a device Stress baseline on the commit just before M12, and compare against that instead of a fixed 20.8 ms.
- Reword line 31 to "20.8 ms, before the power-ups".

### M2 — Frame cost while speaking is never measured at the worst frame
*Source: D2. Lines 39, 113, 175, 215–217, 229, 303–307. Related: S1(c).*

- Line 113 says speech costs "no game-thread work". On the device, mixing and resampling run on the same single core, in the audio interrupt, so they take time from the frame.
- "Well under 0.2 ms" (line 175) has no source.
- Speech plays right after multiball catches, which is the busiest moment of the game. But Stress, the only run that reaches the busiest frame, is silent on purpose.
- The normal-game run only has to avoid frames over 25 ms.

**Fix:**
- Add a debug-only "Stress + voice" mode that loops a word during Stress. The brief's §7 proposed this.
- Pass if the longest frame is within 0.5 ms of the silent baseline (M1).
- Fix line 113.
- Rewrite the reason "Speech in Stress" was rejected (line 307).
- Add a fallback to the frame-time risk row (S1c), for example lower `SPEECH_RATE`.

### M3 — The echo plays underneath the word and fills the stop gaps
*Source: D3. Lines 124, 125, 159, 225. Checked by the parent.*

- The comb filter runs over the whole buffer, so the echo starts about 130 ms into a word that is about 1 s long.
- The silences before T and B, and the "gap before BALL", fill with echo. Line 124 says these silences are what keep the consonants, and the Risks table relies on the gap.
- Line 125 says "after the word", which is not what is built.

**Fix:** choose one, and correct line 125 either way:
- (a) Apply the echo only from the stretched "BAAALL" onwards, so the consonants stay dry.
- (b) Keep the full-word echo, state the trade-off in §1 and Risks, and let the quiz decide with an "Echo 0" comparison.

### M4 — The blind quiz tests telling the words apart, not understanding them
*Source: D4. Lines 35, 86–90, 225.*

- The quiz has two choices, so guessing scores 50 %.
- The listener is the author, who tuned the voice.
- MUL-TI-BALL has three syllables and FIRE-BALL has two, so rhythm alone can pass the quiz.
- Line 90 suggests 10 of each word, but line 206 says "a random word".

**Fix:**
- Narrow Goal 1 to "told apart without the banner".
- Or add a listener who did not tune the voice and writes down what they hear, and/or foil words so rhythm alone cannot pass.
- Say whether the quiz plays 10 of each word or picks at random.

### M5 — The voice setting lists disagree in three places
*Source: S2 + D6 + D7 + W11; same as Z11, C15. Lines 125, 149–160, 199; plan items 66 and 77.*

- §2 lists "echo repeats". No constant exists for it, and the plan fixes the tail at 3 × delay.
- §6 leaves out Glide, but item 77 shows every setting in item 66, and item 66 includes Glide.
- The order of the settings differs between §2 and §6.
- At Echo 80 % the tail is still about 50 % loud when it is cut off.

**Fix:**
- Make §2 the only list, and have §6 say "one row per setting in §2, same order".
- Remove "echo repeats" from §2 and write "the tail is 3 × the delay". Or add the setting everywhere.
- Add Glide to §6.

### M6 — The normal-game pass bar differs in Goal 5, §8 and M13
*Source: S4 + W2 + D13; same as Z12, F2. Lines 39, 217, 589.*

- Goal 5 says "no dropped frames".
- §8 says "no *new* dropped frames, and the longest frame within 0.5 ms of Stress".
- M13 says "no dropped frames".
- Comparing a normal game's longest frame to Stress's is not meaningful.

**Fix:** state one bar, once, in Goal 5, and have §8 point to it. If M2 is adopted, its "Stress + voice" run replaces both.

### M7 — The rule table's column headers overlap
*Source: S3 + W5. Lines 183–186.*

- "M or F caught" and "Same word as the one playing" overlap: the second is a special case of the first.
- "Now" is a vague header for the state column.
- Line 332 calls this table exact, and item 76 tests each cell.

**Fix:** use `| Voice state | Different M/F word caught | Same word caught | U or L caught |`.

### M8 — The Risks table leaves out security, buffer overflow, and a frame-time fallback
*Source: S1 + D9 + D10. Lines 167, 221–230, 316–320.*

- Security is not mentioned. The standard requires it, even if only to say there is nothing to secure.
- Combined maximum settings go over the 2 s buffer: Speed 50 + Stretch 300 + Gap 150 + Echo delay 300. The Voice screen does not show that a word was cut.
- "Speech costs frame time" has measurement but no fallback (see M2).
- Each extra word costs 88 KB and about 40 ms of start-up, and Future Improvements lists four or more extra words.

**Fix:** add these rows:
- "Security: none. No network, no file input, only compiled-in tables."
- "Extreme settings overflow 2 s. Show CUT on the Voice screen and in the printed line; keep the ranges bounded."
- A per-word memory and start-up cost row.

### M9 — An Open Question is already answered by the body
*Source: S5 + D12. Lines 58, 190.*

- Line 58 asks whether audio keeps playing while the system menu is open.
- §5 already stops the word on `kEventPause`, so the answer no longer matters.
- Device lock (`kEventLock`) is not covered.

**Fix:** replace the question with what is still unknown, for example "Does `speech_stop()` on pause click?" or "What happens on `kEventLock`?". Name where it gets answered (the M13 device check).

### M10 — "Costs nothing" claims contradict the rest of the doc
*Source: W1 + W9. Lines 19, 39, 175, 216.*

- "The game pays nothing", "No cost during play" and "costs nothing" all contradict the spec's own "a few calls per word" and the mixing cost.
- A silent Stress run cannot show "costs nothing".

**Fix:**
- Line 19: "During play, speech adds only a few SDK calls per word; no synthesis runs."
- Goal 5 heading: "No synthesis during play."
- Line 216: "…adds no cost when no word is playing."
- Line 175: "estimated at under 0.2 ms; Goal 5 measures it."

### M11 — The fade is stepped and may click; whether the SDK smooths it is unchecked
*Source: D5 (raised as a Nit), W4, W10; same as Z2. Lines 78, 188, 227.*

- The fade sets the volume 1 → 0.5 → 0, once per frame. A sudden gain change on a non-zero waveform is what causes a click.
- `SamplePlayer` has only `setVolume`; `fadeVolume` exists only on FilePlayer.
- The fallback, "make it longer", only makes each step smaller.
- CUJ 3 says "within a few hundredths of a second" where §5 has an exact 2 frames.

**Fix:**
- Add "Does the SDK smooth `setVolume`?" as an open question.
- Name the fallback: one sound channel per player, with a volume envelope through `setVolumeModulator` (check it exists in the 3.1.2 headers).
- Give CUJ 3 the exact time: "over 2 frames (about 40 ms)".

---

## Nits

| ID | Source | Lines | Issue | Fix |
|---|---|---|---|---|
| N1 | D8; same as F1 | 78, 180 | "Same choice the banner makes" is false. The banner keeps the last catch of any kind; speech keeps the last catch with a word. M and U caught together means banner UNSTOPPABLE, voice MULTIBALL. A FIREBALL already playing keeps going after U clears the fire charges. | Reword, and record both mismatches as accepted. |
| N2 | D11 | 35–36, 57 | Goal 1 (clarity) and Goal 2 (low, booming voice) can conflict, and the spec doesn't say which wins. | "If they conflict on the device, clarity wins." |
| N3 | D14 | 37 | "Within one audio buffer, about 12 ms" has no source, and listening can't measure it. | "Starts with the banner, judged by ear", or log the frames. |
| N4 | D15, W3 | 126 | "Same loudness" is wrong: scaling makes the peaks equal, not the loudness you hear. | "Same peak level". |
| N5 | D15 | 30 | The 300–400 Hz speaker roll-off has no source. | Cite one, or mark it as an estimate to check on the device. |
| N6 | D16 | 4 | Status says "Approved" while the spec is in review. | "In review". |
| N7 | D16, S-none; same as C19, Z13 | 237 | §10 doesn't list new CONVENTIONS rule 15. Item 72 drops the rule 2 change. The rule 12 change does nothing. | Make §10 and item 72 agree. |
| N8 | S6 | 264–307 | Alternatives entries don't follow one template. Four have no "How it would work". The colons in the bold labels are inconsistent. | Use one 4-bullet template. |
| N9 | S7, W17 | 49, 50, 109, 237–239, 289, 307 | Cross-references are written three ways. | Use anchor links; link CONVENTIONS.md, CLAUDE.md and README.md. |
| N10 | S8 | 28 | D7 is defined in concepts_brief.md, not the main design. | Fix the reference and add a link. |
| N11 | S9; same as F5 | 125 vs 367 | Echo delay "about 120 ms" vs the default 130 ms. | Say 130 ms. |
| N12 | S10 | 136–142 | The phoneme field list leaves out hiss width and stop closure length. | Add both. |
| N13 | S11 | 74–78 | CUJ 3 covers only M→F. | "The same holds with the words swapped." |
| N14 | S12 | 39 | The source of 20.8 ms isn't named. | Link it (or resolve through M1). |
| N15 | S13 | 167, 173 | Two choices have no recorded alternative: two players vs one, and fixed 2 s buffers vs per-word sizes. | Add a one-line reason for each. |
| N16 | W6 | 27 | "the most exciting moment" is an opinion stated as fact. | "one of the game's biggest events". |
| N17 | W7, W8, W19 | 13, 29, 122 | Aims and generalisations stated as facts ("It sounds like…", "is hard to understand", "never jump"). | "Is meant to sound like…", "can be hard", "moves between sounds". |
| N18 | W12, W13, W14 | 41, 126, 128 | Vague or informal wording: "a little under (−1 dB)", "tiny speaker plays little up there", "never "F2"", "at once". | Use the exact values from the rewrites in the style report. |
| N19 | W15 | 38 | "Close catches" is vague. | "Catches during a playing word don't stutter." |
| N20 | W16 | 19, 53, 98, 313 | "Speech never touches the game state" is said four times. | State it once in the Technical Plan and refer to it elsewhere. |
| N21 | W18 | 267, 268, 273, 288 | Unsupported superlatives in Alternatives ("exactly the C64 sound", "clearest", "often"). | Tone them down as the style report suggests. |
| N22 | W20 | 13, 65, 179 | Capsule kinds capitalised inconsistently (multiball / Multiball / Fireball). | "Multiball capsule", "Fireball capsule"; keep all caps for the spoken words. |
| N23 | W21 | 17, 118 | "Small" synthesizer is not measured. | "A simplified formant synthesizer (after Klatt)". |

---

## Traceability

| Item | Raw findings |
|---|---|
| M1 | D1, S12 |
| M2 | D2, S1(c) |
| M3 | D3 |
| M4 | D4 |
| M5 | S2, D6, D7, W11 (also Z11, C15) |
| M6 | S4, W2, D13 (also Z12, F2) |
| M7 | S3, W5 |
| M8 | S1, D9, D10 |
| M9 | S5, D12 |
| M10 | W1, W9 |
| M11 | D5, W4, W10 (also Z2) |
| N1–N23 | see the Source column |
