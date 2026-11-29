# Round 2, Stage 7: Critic Review of `docs/designs/speech.md` (feature spec, lines 1–323)

**Reviewers:**
- egm-design (D), with feature-spec-standard.md
- egm-structural (S), with feature-spec-standard.md
- egm-style (W), using its persona rules

There was no extra context, and the reviewers did not read the round-1 reports.

**Checked by the parent:** D3 holds. The SDK manual documents `setPlayRange` only as "When used with a repeat of -1, does ping-pong looping, with a start and end position in frames". It says nothing about what the range does when a sample is played once.

## Verdict

**No Blockers. 7 Majors after merging duplicates, plus Nits.**

The spec meets the standard:
- every required section is present;
- the 11 alternatives each give a reason for rejection;
- the headings nest correctly, and the links resolve.

What remains:
- one goal reference, which all five round-2 reviewers flagged;
- a frame-time bar that is fragile;
- an SDK behaviour nobody has checked;
- a tuning tool that can't reach the main clarity risk;
- a few self-contradictions and undefined terms.

Earlier-stage IDs: Z = Stage 5, C/F = Stage 6.

---

## Majors

### M1 — The Voice screen can't change what the clarity risk depends on
*Source: D1. Lines 22, 46, 65, 205, 207.*

- The named fixes for clarity are per-phoneme values: a raised M, a long L with a dip, a loud long F, the ER glide.
- The Voice screen only changes the 11 settings that apply to the whole voice.
- So the fixes most likely to matter go through a slow loop: edit code, rebuild, reinstall. The spec neither describes nor plans that loop.
- Goal 7 ("tuned without code") is met only for the parts that matter least to clarity.

**Fix, pick one:**
- **(a)** Add 3–4 rows for the known hard sounds (M level, L length, L dip, F length), as table entries that apply to particular phonemes or word steps.
- **(b)** State that per-phoneme fixes are code changes, made in rounds of `make speech-wav` and a device install, and plan for those rounds in M13.

### M2 — The Goal 5 pass bar is noisy and has a run that measures nothing
*Sources: D2, also Z1. Lines 32, 40–44.*

- The bar is the single longest frame of two 120 s runs compared within 0.5 ms. The longest of about 6,000 frames changes from run to run.
- "0 dropped frames" can fail on the baseline itself, since the power-ups added load.
- The silent "speech built in" Stress run measures a function that returns on its first line.

**Fix:**
- Run the baseline twice. The margin is the larger of 0.5 ms and the difference between the two runs.
- Change the dropped-frame bar to "no more dropped frames than the baseline (expected 0)".
- Optionally add the average frame time.
- Drop the silent run.

### M3 — "Playing" relies on `setPlayRange` stopping a play-once sample, which the SDK doesn't document
*Source: D3. Checked by the parent. Lines 153, 159, 172.*

- Each sample covers the whole 3 s buffer.
- If the range is ignored when the sample plays once, `isPlaying` stays true for 3 s instead of about 1.66 s.
- A second M catch in that window is then silently ignored, which breaks CUJ 3(a).
- The audio side would also mix up to twice as many samples.
- The Mac tests can't catch this.

**Fix:**
- Add an Open Question with an M12 check: log how long `isPlaying` stays true after one word, in the Simulator and on the device.
- Name a fallback: treat the word as done when `getOffset` passes its length, then call `stop`. Or create the sample with the word's byte count, and on the Voice screen only, rebuild it after a re-render.

### M4 — Wrong goal number for "clarity wins"
*Sources: D5, S1, W7, also Z6, F1. Lines 65, 206.*

"(Goal 2)" should be "(Goal 1)". All five round-2 reviewers found this.

### M5 — The spec depends on the plan for the list of controls
*Sources: S2, W4, also Z7. Lines 46, 147, 183, 220.*

- Goal 7, §2 and §6 point to "item 69's table", which is outside the spec.
- §10 points to "item 72".
- "Item" is never defined in the spec.

**Fix:**
- List the 11 controls, each with a one-line meaning, in §2.
- Keep the ranges and defines in item 69.
- Point §10 to the plan by name.

### M6 — Frame-cost wording contradicts the pass bar
*Sources: W1, D7, S12. Lines 32, 40, 75.*

- "Must not add work", "no measurable frame cost" and "frame time is unchanged" are absolutes.
- §4 and Goal 5 accept mixing cost within 0.5 ms.

**Fix:**
- Line 32: "no synthesis during play; remaining cost within the Goal 5 bar".
- Goal 5 heading: "No synthesis during play; frame cost within the baseline margin".
- CUJ 1: "within the Goal 5 bar".

### M7 — Terms are undefined or defined too late
*Sources: W2, W3, W5, S3, also F3, F4. Lines 40–44, 58, 61, 65–67, 173, 205–208, 300.*

- The "Terms used here" paragraph sits at the end of Non-Goals, after Stress and Overlay are first used.
- Fast start is named but not described.
- M11–M13 are never introduced in the spec.
- "Exams" is undefined.
- "Claude" is never introduced.

**Fix:** move a Terms block to the end of the Overview, and add:
- Fast start;
- "M11–M13 are this design's milestones (Detailed Implementation Plan)";
- "exams = milestone checks";
- "Claude = the coding agent; the author = the project owner".

---

## Nits

| ID | Sources | Lines | Issue → Fix |
|---|---|---|---|
| N1 | D4 | 87, 132, 164–172 | The echo tail counts as playing, so a repeat M during the last ~0.4 s (only echo is heard) is silently ignored → accept it explicitly, or define "playing" as before the word's end, without the tail. |
| N2 | D6, S11, also F5 | 93, 180 | "Returns to the game where it was" holds only if you return to the mode you were in. Picking Normal after Stress → Voice ends Stress. CUJ 4 says "Normal"; §6 says "anything else" → reword both. |
| N3 | D8, also Z8 | 224–307 | Two alternatives are missing: rendering at build time (rejected: the Voice screen needs rendering at run time, and a generated array is close to shipped audio), and a smaller working buffer (two passes, or allocating during init). |
| N4 | D9 | 175 | "It is under 2 s" is not guaranteed → "at most 3.0 s". |
| N5 | D10 | 36, 205 | The Goal 1 test has limits: the author tuned the voice, and the opening sounds alone can tell two words apart → say so in one sentence. Optionally a second listener. |
| N6 | D11, also C8 | 176, 178–189 | What the Voice screen does with `SPEECH_ENABLED 0` is unstated → hide it, or show "speech off". |
| N7 | W6 | 133 | "−1 dB below full scale" is a double negative → "1 dB below full scale (−1 dBFS)". |
| N8 | W8 | 206 | "Head size" is not defined in the spec → resolved by M5's list. |
| N9 | S4 | 63–67, 201–213 | The Open Questions repeat the risks' fallbacks → have them say "see §9". |
| N10 | S5 | 219 | "§9" there means powerups.md §9 → say so. |
| N11 | S6 | 54, 55, 58 | Links go to whole sections → link the specific alternative or section. |
| N12 | S7 | 165–170 | The rule table breaks out of its list item, and the "–" cell is unclear → make "The rule" a paragraph, write "n/a (nothing is playing)", and add "no catch with a word: nothing changes". |
| N13 | S8 | 230–306 | "Cons" is written as a list in two entries and as prose in nine → use one form. |
| N14 | S9 | 8 | The review-report paths are code, not links → make them links. |
| N15 | S10 | 18, 143 | No full citations for Klatt 1980 and Peterson & Barney 1952 → add a short References list. |
| N16 | W9, W13, W17, W18 | 20, 22, 132, 135 | Repeated words, "a hidden one", a hard-to-read echo sentence, "it" with nothing to point at → rewrite as the style report suggests. |
| N17 | W10, W11 | 14, 28, 37 | "the 80s" vs "early-1980s"; unmeasured "biggest event" and a pinball history claim → use one form, tone down. |
| N18 | W12, W14, W15, W19 | 36, 81, 93, 132, 164, 189 | Comma splice in Goal 1; "paddle catches fire"; "reads or sends the values to Claude"; "this is accepted" (by whom?). |
| N19 | W16 | 128–132 | Vague: "presence", "a set time", "rises a little", "a set fraction" → name the setting or the default. |
| N20 | W20, W21, W22 | 57, 169, 172, 176, 251, 256, 264, 270, 293, 312, 319 | Small wording fixes: "is asked from the player", "removes the buffers" → "compiles out", "Buzz at 100" without units, unsupported "most natural" / "impractical" / "simplest", "enough" vs "enough for now", "then … then". |

---

## Traceability

| Item | Raw findings |
|---|---|
| M1 | D1 |
| M2 | D2 (Z1) |
| M3 | D3 |
| M4 | D5, S1, W7 (Z6, F1) |
| M5 | S2, W4 (Z7) |
| M6 | W1, D7, S12 |
| M7 | W2, W3, W5, S3 (F3, F4) |
| N1–N20 | see the Sources column |
