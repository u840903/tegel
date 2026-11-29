# Tegel speech

* **Author:** u840903
* **Date:** 2026-11-29
* **Status:** Brainstorm, reviewed by six independent reviewers (design, codebase details, zoom-out, comprehension, implementation readiness, structure). The author settled the open decisions (see the end).

## Overview

Tegel says **MULTIBALL** and **FIREBALL** out loud when the matching capsule is caught, at the same moment as the banner. The voice should sound like an early-1980s machine: arcade games, the Speak & Spell, the C64's SAM.

Rules set by the author:

* **Synthesis in code only.** No recorded audio, no speech samples, no generated WAV files shipped with the game, no outside text-to-speech service.
* **A formant synthesizer.**
  * A buzzy tone (the "voice") passes through 2–3 resonant filters (the "formants" that make vowels sound different).
  * Noise makes the hissing consonants.
  * Each word is a hand-written list of speech sounds (phonemes), with smooth glides between them.
* **Engine choice.** The SDK's own synth and filters come first, unless analysis shows they can't do it. If so, our own code fills the audio buffer. The author approved skipping the native attempt in that case.
* **Lightweight.** No memory allocation while playing, and it never blocks the game.
* **Tunable.** A debug test screen in the Simulator triggers both words and changes the voice live.
* **Stress is silent.**
* **Success:** the author hears both words clearly.
* **Scope:** speech only. No sound effects, no music, no UNSTOPPABLE or LASER words yet, but a new word must need only new data.

## Analysis

### 1. The SDK's own filters don't fit

These facts were checked in the SDK 3.1.2 headers and manuals:

* **Filters belong to channels, not synths.** A filter is added to a sound channel, and filters on one channel run one after another.
  * Parallel formants would need one synth, one channel and one filter per formant, plus a channel for noise, all started in sync.
  * Chaining band-pass filters on one channel gives the wrong sound.
* **Resonance isn't a bandwidth.** The filter's "resonance" is a number with no documented range, not a width in Hz, so formant widths could only be guessed.
* **Glides would crackle.** Moving the filters from the 50 Hz game loop changes them every 20 ms in steps, which sounds like a zipper. Smoothing them needs callbacks that run on the audio side anyway.
* **Nothing carries over.** None of it can be tested on the Mac, and none of it is reused by the custom path.

**Conclusion (all reviewers):** skip the native attempt and write our own small synthesizer. The analysis above is the recorded reason. An optional one-hour listen to the SDK's VOSIM waveform is allowed, but not required.

### 2. Keep it separate from the game

* **Folder.** The synthesizer is plain C with no Playdate calls, in a new folder `src/speech/`.
  * It is tested on the Mac like the core.
  * A thin layer in `src/platform/speech.c` connects it to the SDK.
* **Outside the game state.** Speech never touches the game state, the settings, recordings or the save file. Replays stay silent, and no version numbers change.
* **Trigger.** The trigger is the existing "capsule caught" event, which already carries the kind. That is the same place the banner starts.
* **Off switch.** `SPEECH_ENABLED` in `config.h` turns it off completely.

### 3. Real-time or rendered once

This is the biggest open question.

* **Real-time.** Our code fills the audio buffer while the word plays.
  * It matches the brief as written.
  * Estimated cost: 1.5–2 ms per frame while a word plays. The busiest frame (20.8 ms today) could reach 22–23 ms during speech: over the 20 ms budget, but under the 25 ms limit where a frame counts as dropped.
  * It needs careful rules for sharing data between the game and the audio thread. In the Simulator the audio really runs on a separate thread.
* **Rendered at start-up.** The same synthesizer code runs once at start-up and writes each word into memory (about 35–70 KB per word). The SDK's sample player then plays it.
  * Zero cost during play, no threading risk, and stop and "is playing" come free.
  * The test screen re-renders a word after each change: one short pause, on that screen only.
  * The sound is still made by code; nothing is recorded or shipped as a file. But it is not "real-time synthesis" as the brief says.

### 4. Which synthesizer

* **Klatt-style resonators.** A buzz through 3 resonant filters, with bandwidths in Hz. This is the textbook formant synthesizer and matches the brief.
* **SAM-style.** The C64's SAM used no filters. It added three sine waves at the formant frequencies and restarted them on every pitch period. It is cheaper, can't go unstable, and is the exact SAM sound.

Both are small. The design can pick one and offer the other as a voice preset later. Neither copies SAM's tables, whose licence is unclear; textbook formant values are used instead.

### 5. What makes the words hard to understand

Phonemes: MULTIBALL = M AH L T IY B AO L, and FIREBALL = F AY ER B AO L. "BALL" is shared, so about 10 sounds cover both words. The hardest parts, most important first:

1. **The final L in BALL** tends to sound like "BAW". Fix: a long L with a dip in loudness, and a falling pitch at the end.
2. **The opening M** sits too low for the Playdate's tiny speaker, so the word can come out as "ULTIBALL". Fix: raise the hum and jump hard into the vowel.
3. **F** is the quietest English consonant. Fix: louder and longer than natural.
4. **"FIRE"** needs a long glide into the R, which needs the third formant.
5. **B** is a short silence, then a fast attack. Without it the word sounds like "MULTI-ALL".

Small-speaker tricks:

* a fixed 4th formant for "presence"
* words 1.3–1.5× slower than natural
* an announcer-style stress: "MUL-ti-BAAALL"

### 6. When two catches come close together

* The banner already restarts on every catch and lasts 0.56 s, while a word takes about 0.7–0.9 s.
* Multiball often leads to more multiball, so repeats are likely. Plain "newest wins" would give "MUL-MULTIBALL".
* The reviewers proposed these rules instead:
  * a repeat of the word that is playing is ignored
  * a different word cuts in, with a few milliseconds of fade so it doesn't click
  * U and L catches stay silent and don't cut anything
  * a multiball catch at the 9-ball cap (which gives points instead of a split) still speaks, because the banner still shows
* A lock against stutter is added only if the author hears a problem.

### 7. Stress and performance

* A silent Stress never measures what speech costs.
* For the real-time engine, the reviewers propose a debug-only "voice loop" on top of Stress, with these device gates:
  1. speech idle: 0 dropped
  2. voice looping: 0 dropped, longest frame ≤ 23 ms, no crackle heard
* Fallbacks, in order: a lower sample rate, then fewer filters, then switching speech off.
* With the rendered-at-start-up engine, a silent Stress is fine.

### 8. The test screen and tuning

* **Entry.** A new Debug menu option, "Voice", opens a screen that takes over the buttons while it is open.
* **Controls.**
  * Up/down picks a control.
  * Left/right changes it; the crank fine-tunes.
  * A speaks, and B switches word.
  * Loop and A/B compare are planned.
* **Plain names.** Controls get plain names, never raw terms like "F2":
  * Voice: Pitch, Speed, Volume, Buzz.
  * Character: Head size (moves all formants together), Sharpness, Retro grit (a lower, crunchier sample rate).
  * Melody: pitch fall, emphasis on BALL.
  * Consonants: hiss loudness, gap before BALL.
* **Presets.** A few named presets to compare: Speak & Spell, SAM, Votrax, Announcer.
* **Getting values back.** The screen prints the current values to the console in source-code form, so they can be pasted back into the code.
* **The device still decides.** The author tunes in the Simulator, but Mac speakers play the bass the Playdate speaker loses. A final check on the device is required, and may mean a second round of tuning there. The test screen works on the device too.
* **A Mac WAV tool.** A Mac-only tool can write a word to a WAV file for quick listening. It is never shipped in the game, so "no WAV files" still holds.

### 9. Tests on the Mac

* The engine renders the same word identically every time, and in any chunk size.
* No invalid numbers, no clipping beyond a small amount, and the word has its exact length.
* It is silent after the word ends and after stop.
* Extreme settings stay safe.
* The word data is checked the way levels are: every sound named exists, every value is in range, and errors name the word and position.

### 10. Documents and order

* **Documents.**
  * This becomes its own design, `docs/designs/speech.md`, with milestones from M11 and items from 66.
  * The main design and the earlier decision D7 ("no audio") get a note that voice is now in.
* **Order.** Should speech come before Laser (M10)?
* **Order of work.**
  1. Plumbing: a plain buzz plays on a catch, and its cost is measured.
  2. The synthesizer with tests, checked by ear with the vowels "AH-EE-OO".
  3. FIREBALL and the test screen.
  4. MULTIBALL.
  5. Game hook-up.
  6. The device performance check.
* **Exam.**
  * A blind quiz on the test screen: a random word plays with no banner, and you name it. You pass at 9 of 10 for each word.
  * Then a check in the game.
  * The style question: "Does it sound like an 80s arcade robot?"

## Goals vs. Non-Goals

* **In-Scope Goals:**
  * MULTIBALL and FIREBALL spoken on catch, synthesized in code, with a robotic early-80s character.
  * Clear on the device speaker.
  * No allocation while playing, and no effect on the game state or replays.
  * Silent in Stress.
  * A debug test screen to trigger and tune the voice.
  * Words added as data only.
  * Mac unit tests for the synthesizer.
* **Out-of-Scope Non-Goals:**
  * Sound effects and music (later; the audio budget is balanced then).
  * UNSTOPPABLE and LASER words (later, as data).
  * General text-to-speech.
  * The SDK's native filter path.
  * Recorded or shipped audio files.
  * A saved voice on/off option (the Playdate's volume is enough).

## Key Decisions & Staging for Next Steps

Decided:

* Our own synthesizer in `src/speech/` (plain C, tested on the Mac), with a thin SDK layer. The native filter attempt is skipped, for the reasons in Analysis §1.
* Triggered from the "capsule caught" event, at the same time as the banner. Outside game state, recordings and saves. Off switch in `config.h`.
* Stress is silent.
* Tuning happens on a debug test screen in the Simulator, with a final check on the device.

Decided after the review (2026-11-29):

1. **Rendered at start-up.** The synthesizer code renders each word once at start-up into memory, and the SDK's sample player plays it. Nothing is recorded or shipped as a file. Zero cost during play and no audio-thread code. The test screen re-renders after each change. Stress can stay silent.
2. **The pinball "MULTIBAAALL" announcer.** The textbook formant synthesizer (Klatt-style resonators, clearer than the SAM style), voiced as an announcer: low pitch, a long stretched BALL with a falling pitch, and an echo. Cost doesn't matter because it is rendered in advance. It still sounds synthesized, which suits the 80s robot character.
3. **Close catches:** a repeat of the word that is playing is ignored; a different word cuts in with a short fade; U and L catches stay silent. (Proposed to the author; to be confirmed by ear.)
4. **Order:** speech comes before Laser (M10).
