# Tegel speech: MULTIBALL and FIREBALL

*   **Author:** u840903
*   **Status:** Approved (2026-11-29, after two review rounds)
*   **Date:** 2026-11-29
*   **Brief:** [docs/planning/speech_brief.md](../planning/speech_brief.md)
*   **Main design:** [docs/designs/tegel.md](tegel.md); power-ups: [docs/designs/powerups.md](powerups.md)
*   **Review reports:** [round 1](../planning/speech_review_round1/), [round 2](../planning/speech_review_round2/)

--------------------------------------------------------------------------------

## Overview

When the paddle catches a Multiball or Fireball capsule, Tegel says the name out loud, at the same moment as the banner. It is meant to sound like a pinball machine's announcer: "MULTI-BAAALL", low and booming, with a falling pitch and an echo. The voice should sound clearly mechanical, like early-1980s arcade speech.

The voice is made entirely by code in the game, with no recordings:

*   **A simplified formant synthesizer, after Klatt (1980).** A buzzing tone, like vocal cords, passes through resonant filters that shape it into vowels, the same way the mouth and throat do. Noise makes the hissing consonants.
*   **Each word is data:** a hand-written list of speech sounds (phonemes) with their lengths and pitch. Adding a word later means adding data, not code.
*   **Rendered once at start-up.** The synthesizer writes each word into memory, and the Playdate's sample player plays it when a capsule is caught. During play, speech costs a few SDK calls per word and no synthesis.

A Voice test screen in the debug build plays either word, or one picked at random without showing which, and changes the voice live. The author tunes it by ear on the device.

This is the game's first sound. Sound effects and music come later.

**Terms used here.**

*   *Stress*, *Overlay* and *Fast start* are the existing debug modes in the Debug menu (see tegel.md). Stress keeps the game at its busiest load. Overlay shows frame times. Fast start begins each new game at top speed.
*   *M11–M13* are this design's three milestones, defined in the [Detailed Implementation Plan](#detailed-implementation-plan). M11 builds the synthesizer, M12 puts the voice in the game, and M13 adds the Voice screen and tuning. Each ends with an *exam*: checks by Claude and the author.
*   *Claude* is the coding agent that implements this plan. *The author* is the project owner, who plays the builds and judges them.

## The Problem

*   **Big moments are silent.** A Multiball or Fireball catch changes play more than any other catch, and today only the banner marks it. The author wants a spoken call-out, as on pinball machines.
*   **Sound was ruled out.** Decision D7 in the [concepts brief](../planning/concepts_brief.md) says version 1 has no sound, and the main design follows it. The power-ups design planned "a voice call-out per kind once the game has sound". This design brings in the voice only, and leaves the rest of D7 standing.
*   **Recorded speech is not wanted.** The author wants the voice made in code: no samples, no recordings, no text-to-speech service. Synthesized speech can be hard to understand, so clarity is the main risk.
*   **The speaker is tiny.** The Playdate's speaker is expected to play little below about 300–400 Hz (an estimate, to be confirmed by ear on the device). Low sounds like the "M" at the start of MULTIBALL can vanish, and words that sound clear on Mac speakers can blur on the device.
*   **Frame time is tight.** The busiest frame was last measured at 20.8 ms against a 20 ms budget (2026-11-28, before the power-ups; they have added load since). Speech must run no synthesis during play, and its remaining cost must pass Goal 5.

## Goals

1.  **The two words can be told apart without the banner.** In play the banner always names the catch, so the voice only has to make the two known words recognizable. Measured on the device with the Voice screen's hidden word: the screen plays a random word without naming it; the author names it, then presses B to see it. Pass: at least 9 of 10 right for each word. Limits: the listener is the author, who tuned the voice, and with two choices the opening sounds alone can tell the words apart. The test shows the words are distinguishable, not that a stranger would understand them.
2.  **It sounds like an early-1980s pinball announcer.** Low, a long falling "BAAALL", an echo, and clearly a machine. Measured by the author on the device: "Does it sound like a pinball machine's announcer robot?" Yes or no. If this goal and Goal 1 pull against each other, Goal 1 wins.
3.  **It speaks at the right time.** The word is started in the same frame as the banner. Measured by ear: catch an M and an F capsule, and the word comes with the banner.
4.  **Catches during a playing word don't stutter.** A catch of the word that is already playing doesn't restart it. A catch of the other word stops the playing word and starts the new one. Unstoppable and Laser catches say nothing and stop nothing. Measured by Mac tests of the rule, and by the author listening on the device.
5.  **No synthesis during play, and no extra dropped frames.** This is the one pass bar for frame time; §8 and the exams point here. In M12, on the device, with one build:
    *   Stress for 120 s (Stress is silent).
    *   Stress for 120 s with words playing (a local, uncommitted build; see M12).
    *   **Pass:** no more dropped frames with words than without. The longest and average frame from the debug log are reported for both runs, but not gated: the debug timer measures the time between frames, which follows the 50 Hz display and can barely show a cost of a fraction of a millisecond.
6.  **Start-up stays quick.** Rendering both words at start-up takes under 1 second on the device. Measured with a timer in the debug build's log.
7.  **The voice-wide settings can be tuned without code.** The author changes the 11 voice settings (§2) on the Voice screen, hears the result when A is pressed, and reads the values off the screen. Changes to single phonemes, such as the M's hum or the L's dip, are made in code by Claude, in rounds the author listens to (M13). Measured by the author tuning on the device.
8.  **Adding a word is data only.** A new word needs a new entry in the word list, new phoneme entries if needed, and a line in the capsule-to-word table. Measured by the Mac tests, which check every word and every phoneme (unknown phonemes, values out of range).

## Non-Goals

*   **Sound effects and music.** They come later, together with a speech volume setting and the balance between them.
*   **UNSTOPPABLE and LASER as words.** They are added later, as data. Until then those catches are silent.
*   **General text-to-speech.** There is no engine that turns any text into speech. Words are written by hand as phoneme lists.
*   **Synthesizing during play.** Words are rendered at start-up; nothing is synthesized while the game runs (see [real-time synthesis](#synthesizing-in-real-time-while-the-word-plays)).
*   **The SDK's own synthesizer and filters.** They don't fit (see [the SDK's synthesizer](#the-sdks-own-synthesizer-and-filters)).
*   **Recorded or shipped audio files.** No WAV or other audio file is part of the game. A Mac-only tool that writes a word to a WAV file for quick listening is allowed; its output is never put in the game.
*   **A voice on/off option in the menu.** The Playdate's volume buttons are enough for now. An off switch exists only in `config.h`, for development.
*   **Speech in Stress, replays or recordings.** Stress is silent (§5); speech is outside the game state, so replays and recordings are unaffected ([Non-Functional Requirements](#non-functional-requirements)).
*   **Voice presets and a scored quiz.** The author chose the announcer voice in the brief, and keeps the hidden-word tally by hand.

## Open Questions

*   **Does the speaker carry the low announcer voice?** A low voice and a clear "M" pull against each other on a tiny speaker. Answered by ear on the device in M12 and M13. Clarity wins (Goal 1 over Goal 2). See §9.
*   **Does switching from one word to another click?** Answered by ear on the device in M12. See §9 for what happens if it does.
*   **Does the echo blur the consonants?** Answered in M13 by the hidden-word test with the echo on and off. See §9.

## As built: tuning and more words (2026-11-29)

*   **Clicks and hiss** (the author heard a harsh "kitizzzsh"): hiss now hands over from where the previous sound's hiss ended (a T's burst is over), voice and hiss levels are smoothed (`SPEECH_VOICE_SMOOTH_MS` 4, `SPEECH_HISS_SMOOTH_MS` 15) so nothing switches with a click, and the voice fades out over a word's last 40 ms (`SPEECH_END_FADE_MS`).
*   **Hissy sounds can use a bypass:** `hiss_hz` 0 means flat noise tilted up 6 dB per octave, with no band (Klatt's AB path). Research: a natural F is flat, weak noise at -15 to -25 dB below the vowel, and the vowel's formant glide out of it carries much of the cue.
*   **By ear:** T has no hiss; F has no hiss but lip formants (300/1100/2200 Hz, 50 ms), chosen over flat F noise at -15, -20 and -25 dB; echo 25%.
*   **All four power-ups speak:** UNSTOPPABLE and LASER were added (phonemes EH, Z, N, S, AA, P). S is flat bypass noise at about -15 dB; Z is voiced with a trace of hiss. `speech_pick` takes the last caught kind on a frame, as before. Four 3 s buffers: about 529 KB.

## Critical User Journeys (CUJs)

### CUJ 1: Multiball is announced

*   **Given**: A game is in Play.
*   **When**: The paddle catches a Multiball (M) capsule, including when the game already has 9 balls.
*   **Then**: On the same frame, the MULTIBALL banner starts and the voice says "MULTI-BAAALL": low, with a long falling "BAAALL" and an echo. The balls split as before. Frame time stays within Goal 5's bar.

### CUJ 2: Fireball is announced

*   **Given**: A game is in Play.
*   **When**: The paddle catches a Fireball (F) capsule.
*   **Then**: The FIREBALL banner and the word "FIRE-BAAALL" start together, and the paddle gains its fire charge, as today.

### CUJ 3: Catches during a playing word

*   **Given**: The voice is saying MULTIBALL.
*   **When**: (a) another M capsule is caught; (b) an F capsule is caught; (c) a U or L capsule is caught.
*   **Then**: (a) The word plays on without restarting, while the banner restarts as today. (b) MULTIBALL stops and FIREBALL starts at once. (c) The voice is unaffected, and the UNSTOPPABLE or LASER banner shows as today. The same holds with the two words swapped.

### CUJ 4: Tuning the voice

*   **Given**: A debug build on the device (`make install DEBUG=1`).
*   **When**: The author picks Voice in the Debug menu, changes Pitch with left and right, and presses A.
*   **Then**: The game is replaced by the Voice test screen. The word is rendered again with the new pitch and plays. Every value is on the screen. The author reads the values off the screen or sends them to Claude, who stores them as the defaults. Choosing the Debug mode that was active before Voice (usually Normal) returns to the game where it was; choosing another mode applies that mode, as today.

### CUJ 5: The hidden word

*   **Given**: The Voice test screen, on the device.
*   **When**: The author sets Word to `?` and presses A.
*   **Then**: A random word plays and the screen shows only `?`. The author says which word it was, then presses B, and the screen shows the word. The author keeps the tally.

## Technical Plan (Architecture)

Speech is a new, separate part of the game. It follows the project's existing split:

*   **`src/speech/`** is plain C with no Playdate calls, tested on the Mac. It turns a word into sound samples, and holds the rule for when to speak.
*   **`src/platform/speech.c`** connects it to the Playdate. It renders the words at start-up and plays them.
*   **The core (`src/core/`) does not change.** Speech never touches the game state, settings, recordings or the save file. Replays stay silent and no version numbers change.

```text
 start-up                                     during play (each frame)
 --------                                     ------------------------
 voice settings (config.h)                    game_step -> events
 phoneme table (src/speech)                         |
 word list     (src/speech)                         v
        |                                     fx_frame (banner, as today)
        v                                     speech_frame:
 speech_render(word, voice) ---> int16 buffer   w = speech_pick(events)        (src/speech)
   (src/speech, plain C)          per word      if speech_should_play(now, w)  (src/speech)
        |                                          speech_play(w): stop, play
        v                                           |
 AudioSample of the word's length  -----------> one SamplePlayer ---> speaker
   (src/platform/speech.c)                      (the SDK mixes it on the audio side)
```

### 1. How a word becomes sound

*   **The source.** A buzz at the voice's pitch, like vocal cords. Its shape is set by the Buzz setting: from a sawtooth to a narrow pulse, which sounds more robotic. Noise (hiss) is the source for F and the burst of T.
*   **The filters.** The buzz passes through 3 resonant filters in a row, set to the 3 formant frequencies of the current sound. A 4th filter, fixed at 3.5 kHz, boosts the band where the small speaker is clearest. Each filter is set by a frequency and a width, both in Hz. The hiss passes through its own filter, which puts it in a high band (F) or a burst band (T).
*   **Glides.** In speech the mouth moves between sounds; it does not jump. At the start of each phoneme, the formant frequencies and widths and the buzz and hiss levels glide to the new phoneme's values over the Glide time (40 ms by default). The pitch moves smoothly across each phoneme.
*   **Pitch melody.** Each phoneme in a word gives a target pitch as a percentage of the voice's base pitch. The announcer melody rises by about 15 % on "MUL", then falls slowly through a long "BAAALL".
*   **Stops (B, T).** A short silence, then the sound starts abruptly: a fast rise of the voice for B, a burst of hiss for T. Without the silence, the words lose their consonants ("MULTI-ALL"). A short silence also comes before "BALL".
*   **The echo.** Starting one echo delay (130 ms by default) after the word begins, a delayed copy is mixed in under the word and continues after it. Each repeat is the Echo level (35 % by default) as loud as the one before. The buffer continues for 3 delays after the word; repeats after that are cut, and the fade-out hides the cut. The echo can partly fill the silences before T and B. The author accepts this, and M13 checks it with the echo on and off.
*   **Finishing.** The word fades in and out over 5 ms so it never clicks. Then the whole word is scaled so its loudest sample is 1 dB below full scale (−1 dBFS). Every word therefore has the same peak level, whatever the settings.

**Sample rate:** 22,050 samples per second, half the Playdate's output rate. The SDK converts it while playing. Speech needs nothing above 11 kHz, the speaker's output there is small, and the lower rate halves the memory and the rendering time.

**Math:** the synthesizer needs `cosf` and `expf` to set up its filters. That is allowed outside `src/core/`; the no-trig rule (CONVENTIONS rule 12) applies to the core only, where results must be identical on every machine. Speech is not part of replays.

### 2. Data: phonemes, words and the voice

All three are plain tables, so a new word is data only:

*   **Phoneme table** (`src/speech/phonemes.c`). One row per sound, in whole numbers: name; kind (vowel, nasal, liquid, stop, fricative, or silence); 3 formant frequencies and 3 widths (Hz); voice level and hiss level (percent); hiss band frequency and width (Hz); normal length (ms); and for stops, the silence before the release (ms). Values start from published measurements (Peterson & Barney 1952; Klatt 1980), then are tuned by ear. They are not copied from SAM or any other product.
*   **Word list** (`src/speech/words.c`). Each word is a list of steps. Each step names a phoneme and sets its pitch target and its level; it may override the phoneme's length. A single list of word names produces the word ids and the names shown on the test screen, so they cannot get out of step.

    MULTIBALL = M · AH · L · T · IY · (gap) · B · AO · L. FIREBALL = F · AH · IY · ER · (gap) · B · AO · L ("FIRE" is written as AH gliding into IY, then ER). The gap is a silence step whose length is the Gap setting. "BALL" is the same in both.
*   **Voice settings.** 11 settings apply to the whole voice:
    *   **Pitch:** base pitch (Hz).
    *   **Speed:** speaking speed.
    *   **Head size:** scales the formants; smaller sounds higher and more robotic.
    *   **Buzz:** the source's shape, from sawtooth to narrow pulse.
    *   **Glide:** the glide time between sounds.
    *   **Pitch fall:** how far the pitch falls by the end of the word.
    *   **BALL stretch:** how long "BAAALL" is.
    *   **Hiss:** how loud F and the T burst are.
    *   **Gap before BALL:** the silence before "BALL".
    *   **Echo:** the echo level.
    *   **Echo delay:** the time between repeats.

    One table in `src/speech/synth.c` lists them with their `config.h` defaults and their test-screen ranges and steps (item 69). The test screen, the printed values and the tests all go through it.

### 3. Rendering at start-up

*   `speech_init` (from `kEventInit`) renders each word once into its own fixed-size buffer.
*   The buffers are static arrays of 16-bit samples, 3.0 s each at 22,050 Hz. They are never allocated. The synthesizer works in one shared static float buffer of the same length, used by one word at a time. A word longer than its buffer is cut, with its fade-out applied at the cut; the test screen and the log say so.
*   Each word's buffer is wrapped once as an SDK sample of exactly the word's length, so the player stops at the end of the word. Nothing is allocated after start-up during play. The debug Voice screen is the one exception: after a re-render it frees and re-creates the two samples, while the game is frozen.
*   Expected time: about 40–60 ms per word on the device (an estimate: about 100 processor cycles per sample, about 1.7 s of samples per word). Goal 6 allows 1 s.

### 4. Playing

*   One `SamplePlayer` is created at start-up, on the default sound channel. Music and effects later get their own channels, and the balance between them is set then.
*   **During play, speech costs a few SDK calls per word** (stop, set the sample, play). The SDK mixes the sample on the audio side; that work runs on the same processor, so it still takes time from the frame. Its cost is estimated at under 0.2 ms per frame. Goal 5 checks that it causes no extra dropped frames.

### 5. When to speak

*   **Mapping.** A table maps each capsule kind to a word: Multiball → MULTIBALL, Fireball → FIREBALL, Unstoppable and Laser → none.
*   **One word per frame.** `speech_frame` runs once per frame, right after `fx_frame`. It looks at this frame's catch events and keeps the **last one that has a word**. The banner instead shows the last catch of any kind, so if an M and a U are caught in the same frame, the banner says UNSTOPPABLE and the voice says MULTIBALL. The author accepts this. A FIREBALL already playing also plays on after a U catch replaces the fire charges (the paddle holds one kind of charge; see powerups.md).

**The rule.**

| Voice state | Caught: a word different from the playing one | Caught: the playing word | Caught: U or L only, or nothing |
|---|---|---|---|
| silent | speak it | n/a (nothing is playing) | nothing |
| a word is playing | stop the playing word, speak the new one | ignore (the word plays on) | nothing |

*   **Playing** includes the echo tail. A repeat catch while only the fading echo is heard is ignored; the author accepts this. A word that has ended, tail included, can always be spoken again.
*   **The switch is a plain stop and play.** The author chose this, and wants a different word to always switch. If the device check in M12 hears a click, see §9.
*   **Stress is silent.** `speech_frame` returns at once while Stress is on.
*   **Pause, lock and the system menu.** When the system menu opens (`kEventPause`) or the device locks (`kEventLock`), the word stops. Docking the crank (the game's own pause) and losing a life let the word finish: it is at most 3.0 s.
*   **Off switch.** `SPEECH_ENABLED 0` in `config.h` makes the game silent: nothing is rendered, no player is created, the sample buffers are left out, and every speech call does nothing. The synthesizer's working buffer stays; the author chose not to remove it.

### 6. The Voice test screen (debug builds only)

*   **Opening it.** It is a fifth choice in the existing Debug menu: Normal, Overlay, Stress, Fast start, **Voice**. While Voice is chosen, the game does not run: `main.c` skips game input, the game step, effects, recording and sprite drawing (so Overlay isn't drawn), and draws the test screen instead. Choosing the mode that was active before returns to the game where it was. Choosing another mode applies that mode, as choosing it from the game does today.
*   **The screen.** One row per control, with its value; a marker on the selected row:
    *   **Word:** MULTIBALL, FIREBALL or `?` (a hidden random word).
    *   **One row per voice setting** (§2), in the same order.
    *   A `CUT` warning when the current settings make a word longer than its buffer.
    *   With `SPEECH_ENABLED 0`, the screen opens and shows `SPEECH OFF`, and A and B do nothing.
*   **Controls.**
    *   Up and down pick a row. Left and right change it by one step.
    *   A: if a setting changed since the last render, render both words again; then play the selected word. With `?`, play a random word and show only `?`.
    *   B: after a hidden word, show which word it was. Otherwise play the last word again without re-rendering.
*   **Getting values back into the code.** The values are on the screen. Each re-render also logs them as `#define` lines in `config.h` form, which can be read in the Simulator's console. The author reads the values off the screen or sends them to Claude, who copies them in. Nothing is saved on the device.

### 7. A listening tool on the Mac

`make speech-wav` builds a Mac program from the same `src/speech/` code. It writes each word with the default voice to a WAV file in `build/speech/`, which git ignores. It lets Claude check phonemes while writing them. The files are never part of `Tegel.pdx`.

### 8. Frame time and memory

*   **During play:** a few SDK calls per word, plus the SDK's mixing. The pass bar is Goal 5.
*   **At start-up:** about 0.1 s for both words (estimate), logged in debug builds.
*   **Memory:** 2 × 132 KB of 16-bit sample buffers plus a 264 KB float working buffer: about 530 KB, plus tables under 2 KB. The Playdate has 16 MB.

### 9. Risks

| Risk | Mitigation |
|---|---|
| The words can't be told apart on the device | Heard on the device in M12, tuned on the device in M13, hidden-word test (Goal 1). The hard sounds have fixes: a raised M and a long L with a dip in level (phoneme values, changed in code rounds), a loud long F (Hiss), a long "BAAALL" (BALL stretch) and a gap before B (Gap before BALL). |
| Low announcer voice vs the tiny speaker | Pitch and Head size are settings; tuning happens on the device; clarity wins (Goal 1 over Goal 2). |
| The echo blurs the consonants | M13 runs the hidden-word test with the echo on and off; if the dry voice scores better, the echo is lowered. |
| A click when one word switches to another | Heard on the device in M12. The author wants a different word to always switch, so the fallback is a fade: a second player, with the old word's volume lowered over a few frames while the new word starts. It gets its own short design before it is built. |
| Speech costs frame time | Measured with Stress while words play (Goal 5). **Fallback:** lower `SPEECH_RATE` to 11,025, or ship with `SPEECH_ENABLED 0` until fixed. |
| A word doesn't fit its buffer | Each setting at its minimum or maximum, one at a time, is tested to fit 3.0 s. Combinations can still overflow; the test screen shows `CUT`, and the word ends with its fade. |
| Start-up gets slow | Measured; under 1 s allowed. Lower sample rate or shorter echo if needed. |
| Tuned values lost | Shown on the screen and logged; Claude stores them in `config.h` and the tables. |
| Security | None to manage: no network, no file input, and speech reads only tables compiled into the game. |

### 10. Documents

*   **[docs/designs/tegel.md](tegel.md):** the Overview, Non-Goals and Music alternative say "no sound". Add that the voice is now in, and point here.
*   **[docs/planning/concepts_brief.md](../planning/concepts_brief.md):** mark D7 ("no audio") as partly replaced: voice only.
*   **[docs/designs/powerups.md](powerups.md):** the banner bullet in its §9 ("What the player sees") points here for the voice.
*   **[CONVENTIONS.md](../../CONVENTIONS.md):** rule 2 adds the sample functions, with the Voice screen exception; new rule 15 covers `src/speech/` (the Detailed Implementation Plan, item 72).
*   **[CLAUDE.md](../../CLAUDE.md):** key documents and the current milestone, at the end of each milestone.
*   **[README.md](../../README.md):** "How to play" mentions the voice. The Debug section describes the Voice screen and `make speech-wav`.

## Alternatives Considered

### The SDK's own synthesizer and filters

*   **How it would work:** one SDK synth per formant, each on its own sound channel with a band-pass filter, all playing the same buzz in step, plus a noise synth on another channel. The game would move the filters for each phoneme.
*   **Pros:** uses the SDK as it is; no synthesizer code of our own.
*   **Cons:**
    *   A filter belongs to a channel, and filters on one channel run one after another, so parallel formants need 3–4 synths and channels started in exact step.
    *   The filter's "resonance" has no documented range and is not a width in Hz, so formant widths can only be guessed.
    *   Moving the filters from the game loop changes them only every 20 ms, which gives a stepped "zipper" sound. Smoothing it needs callbacks that run on the audio side anyway.
    *   None of it can be tested on the Mac, and none of it would carry over if it failed.
*   **Reason for Rejection:** It can't give clear consonants or smooth glides without the same audio-side code as our own synthesizer, and it is harder to test. The author approved skipping it.

### Synthesizing in real time while the word plays

*   **How it would work:** our synthesizer runs in an SDK audio callback and fills the sound buffer as the word plays.
*   **Pros:** tweaks could apply mid-word; no sample buffers in memory.
*   **Cons:**
    *   An estimated 1.5–2 ms per frame while speaking, when the busiest frame is already over the 20 ms budget.
    *   The callback runs on a separate audio thread in the Simulator, which needs careful rules for sharing data with the game.
*   **Reason for Rejection:** Rendering once at start-up gives the same sound with no synthesis during play and no threading. The author chose it.

### Rendering at build time

*   **How it would work:** the Mac tool renders each word into a `const int16_t` array in a generated C file, which the game plays directly.
*   **Pros:** no start-up rendering and no float working buffer.
*   **Cons:** the Voice screen needs the synthesizer on the device anyway; a generated sample array is close to shipped audio, which the brief rules out.
*   **Reason for Rejection:** It saves little and goes against the author's "made in the game's code" rule.

### SAM-style synthesis (three sine waves instead of filters)

*   **How it would work:** as the C64's SAM did, three sine waves at the formant frequencies are added together and restarted on every pitch period.
*   **Pros:** cheap, can't become unstable, and close to the C64 sound.
*   **Cons:** formant widths can't be controlled, which is expected to reduce clarity.
*   **Reason for Rejection:** With rendering at start-up the cost no longer matters, and clarity is Goal 1. Buzz at its maximum (100, a narrow pulse) gives a harsher, more robotic sound if wanted.

### Recorded speech, or text-to-speech made outside the game

*   **How it would work:** a recorded voice or an outside text-to-speech service makes the words, and the game ships them as audio files.
*   **Pros:** sounds like a real person.
*   **Cons:** not made in code; needs a voice or a service; files in the game.
*   **Reason for Rejection:** The author ruled it out: the voice must be made by the game's code.

### LPC speech (the Speak & Spell's chip)

*   **How it would work:** the TMS5100-family chips in the Speak & Spell played frames of filter values taken from analysing real recorded speech.
*   **Pros:** the authentic Speak & Spell sound.
*   **Cons:** the frames come from recordings, which the author ruled out; writing filter frames for every 25 ms of speech by hand is not practical.
*   **Reason for Rejection:** It depends on recorded speech.

### "Newest catch wins" for close catches

*   **How it would work:** every M or F catch restarts the voice with its word, like the banner restarts.
*   **Pros:** no extra state; always matches the banner.
*   **Cons:** multiball can cause more multiball catches within a second, which gives "MUL— MUL— MULTIBALL".
*   **Reason for Rejection:** A repeat of the playing word is ignored instead. A different word still switches (§5).

### Two players with a fade on every switch

*   **How it would work:** two players take turns; on a switch the old one's volume steps down over a few frames while the new word starts on the other.
*   **Pros:** less risk of a click.
*   **Cons:** a small state machine (which word on which player, fades in progress, reusing a fading player), and stepped volume changes can click themselves.
*   **Reason for Rejection:** The author chose a plain stop and play. It is the fallback if the device check hears a click (§9).

### A lock against stutter (no new word for 0.3 s)

*   **How it would work:** after a word starts, no other word can start for 0.3 s.
*   **Pros:** prevents any rapid switching.
*   **Cons:** during the lock the banner and the voice can show different kinds.
*   **Reason for Rejection:** Ignoring repeats already removes the stutter. A lock can be added later if the author hears a problem.

### A voice on/off option in the menu

*   **How it would work:** a "Voice: On/Off" system menu item, saved with the high score.
*   **Pros:** players can turn the voice off.
*   **Cons:** uses one of the 3 system menu slots. Saving it would change the save format, which resets the saved high score.
*   **Reason for Rejection:** The Playdate's volume buttons are enough for now.

### Speech in Stress

*   **How it would work:** Stress speaks its catches like a normal game.
*   **Pros:** every Stress run would include the cost of playing speech.
*   **Cons:** catches happen almost every frame in Stress, so it would be constant noise; the author wants it silent.
*   **Reason for Rejection:** The cost is measured once, in M12, with a local build that speaks during Stress (Goal 5). The committed Stress stays silent.

### Buffers sized to each word, a smaller working buffer, and voice presets

*   **How it would work:** each word's buffer is sized to its length; or the synthesizer renders in two passes (find the peak, then render again scaled) without a float buffer; or the test screen offers ready-made voices.
*   **Pros:** less memory; quicker switching between styles.
*   **Cons:** sized buffers need allocation when the voice changes; two passes double the render time; presets reopen a style choice the author already made.
*   **Reason for Rejection:** Fixed 3 s buffers and one float buffer cost about 0.5 MB of 16 MB and never allocate during play. The author chose the announcer.

## Non-Functional Requirements

*   **Performance:** no synthesis during play, and the frame-time bar in Goal 5; start-up rendering under 1 s on the device (Goal 6).
*   **Memory:** about 530 KB of static buffers, never allocated at run time. The two SDK sample wrappers are created at start-up and re-created only by the debug Voice screen (CONVENTIONS rule 2).
*   **Determinism:** speech is outside the game state, so replays and their checksums are unchanged.
*   **Rollback:** `SPEECH_ENABLED 0` in `config.h` makes the game silent (§5).

## Future Improvements

*   **UNSTOPPABLE and LASER** as words, added as data.
*   **Sound effects and music**, together with a speech volume setting and the balance between them.
*   **More announcer lines**, for example "LEVEL CLEAR" or "GAME OVER", as data. Each word costs 132 KB and about 50 ms of start-up; phrases longer than 3 s need a larger `SPEECH_MAX_SAMPLES`.

## References

*   Klatt, D. H. (1980). "Software for a cascade/parallel formant synthesizer". *Journal of the Acoustical Society of America* 67(3), 971–995.
*   Peterson, G. E. and Barney, H. L. (1952). "Control methods used in a study of the vowels". *Journal of the Acoustical Society of America* 24(2), 175–184.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

The work is three milestones, M11 to M13. They are done before Laser (M10 in [powerups.md](powerups.md)), despite the higher numbers. Each milestone ends with `make` passing, the author's exam, the document updates for that milestone (always including `CLAUDE.md`'s current milestone), and one commit. Item numbers continue from the power-ups design, which ends at 65.

**Rules for this plan:**

*   **Paths** are relative to the project root.
*   **Constants** live in `src/config.h` (CONVENTIONS rule 7), with the names given here. The test-screen ranges and steps live in the settings table in `synth.c`; they are limits for the debug screen, not tuning values.
*   **What is exact here:** the module boundaries, the API, the data layout, the speaking rule, the length arithmetic and the tests. The render passes describe the method and the choices that change what is heard. Details not stated (filter coefficient timing, the noise generator's internals) are the implementer's choice, as long as the tests pass.
*   **Starting values:** the phoneme values, the word step values and the voice defaults are tuned by ear; the final values replace these in `config.h`, `phonemes.c` and `words.c`.
*   **Terms:** a *step* is one entry in a word's step list; a *pass* is one stage of rendering. *Voice level* and *hiss level* are a phoneme's source levels; *step level* is a step's gain; *hiss gain* is `VOICE_HISS_PCT`; *echo feedback* is `VOICE_ECHO_PCT`.

**Exams.** Every milestone exam has three parts:

*   **Claude checks:** the build, the tests and the Simulator.
*   **Author checks:** questions to answer and measurements to report.
*   **Pass:** what must be true.

### M11: The synthesizer on the Mac

M11 builds the synthesizer as plain C, with tests and a listening tool, but doesn't touch the game.

#### 66. `src/config.h` (Modify)

*   `SPEECH_ENABLED` 1, the off switch.
*   `SPEECH_RATE` 22050 (samples per second).
*   `SPEECH_MAX_SAMPLES` 66150 (3.0 s per word).
*   `SPEECH_MAX_STEPS` 32 (most steps in one word).
*   `SPEECH_CTRL_BLOCK` 64 (samples between filter updates, about 3 ms).
*   `SPEECH_FADE_MS` 5 (fade-in and fade-out of every word).
*   `SPEECH_PEAK` 29204 (the loudest sample after scaling, −1 dBFS of 32767).
*   `SPEECH_PRESENCE_HZ` 3500 and `SPEECH_PRESENCE_BW` 300 (the fixed 4th formant).
*   `SPEECH_PULSE_PCT` 10 (pulse width, percent of the pitch period).
*   `SPEECH_B_RISE_MS` 20 (the voice's rise after B's silence).
*   `SPEECH_T_BURST_MS` 15 (T's burst of hiss).
*   `SPEECH_MIN_BW_HZ` 40 and `SPEECH_MAX_F_PCT` 45 (filter limits: widths at least 40 Hz, frequencies at most 45 % of `SPEECH_RATE`).
*   `SPEECH_ECHO_TAIL` 3 (the buffer continues for this many echo delays after the word).
*   `SPEECH_NOISE_SEED` 0x9E3779B9u (the noise generator's start value).
*   **Voice defaults:** `VOICE_PITCH_HZ` 110, `VOICE_SPEED_PCT` 80, `VOICE_HEAD_PCT` 100, `VOICE_BUZZ_PCT` 30, `VOICE_GLIDE_MS` 40, `VOICE_FALL_PCT` 30, `VOICE_STRETCH_PCT` 180, `VOICE_HISS_PCT` 100, `VOICE_GAP_MS` 40, `VOICE_ECHO_PCT` 35, `VOICE_ECHO_MS` 130. Their meanings and ranges are in item 69's table.

#### 67. `src/speech/phonemes.h`, `src/speech/phonemes.c` (Create)

*   `typedef enum { PH_SIL, PH_M, PH_AH, PH_L, PH_T, PH_IY, PH_B, PH_AO, PH_F, PH_ER, PH_COUNT } PhonemeId;`
*   `typedef enum { PK_SILENCE, PK_VOWEL, PK_NASAL, PK_LIQUID, PK_STOP, PK_FRICATIVE } PhonemeKind;` Kind changes rendering only for `PK_STOP` and `PK_SILENCE`; the other kinds are labels.
*   `Phoneme` holds `int` fields:
    *   `const char* name`, `PhonemeKind kind`
    *   `f1`, `f2`, `f3`, `bw1`, `bw2`, `bw3` (Hz)
    *   `voice` and `hiss` (source levels, percent)
    *   `hiss_hz` and `hiss_bw` (the hiss band, Hz; 0 when `hiss` is 0)
    *   `ms` (normal length)
    *   `closure_ms` (stops only: silence at the start of the step, inside its length; 0 for the others)
*   `extern const Phoneme PHONEMES[PH_COUNT];`
*   **Starting values** (male averages from Peterson & Barney 1952 and Klatt 1980; M's F1 is raised to 350 Hz for the speaker):

| Phoneme | Kind | f1, f2, f3 | bw1, bw2, bw3 | voice | hiss | hiss_hz, hiss_bw | ms | closure_ms |
|---|---|---|---|---|---|---|---|---|
| SIL | silence | 500, 1500, 2500 | 60, 90, 150 | 0 | 0 | 0, 0 | 50 | 0 |
| M | nasal | 350, 1100, 2200 | 80, 200, 300 | 70 | 0 | 0, 0 | 80 | 0 |
| AH | vowel | 640, 1190, 2390 | 80, 90, 150 | 100 | 0 | 0, 0 | 90 | 0 |
| L | liquid | 400, 900, 2800 | 80, 100, 200 | 80 | 0 | 0, 0 | 90 | 0 |
| T | stop | 400, 1600, 2600 | 80, 120, 200 | 0 | 100 | 4000, 2000 | 70 | 40 |
| IY | vowel | 270, 2290, 3010 | 60, 90, 150 | 100 | 0 | 0, 0 | 100 | 0 |
| B | stop | 300, 900, 2200 | 80, 120, 200 | 100 | 0 | 0, 0 | 60 | 40 |
| AO | vowel | 570, 840, 2410 | 80, 90, 150 | 100 | 0 | 0, 0 | 180 | 0 |
| F | fricative | 400, 1400, 2500 | 80, 120, 200 | 0 | 120 | 4500, 3000 | 130 | 0 |
| ER | liquid | 490, 1350, 1690 | 80, 100, 120 | 100 | 0 | 0, 0 | 120 | 0 |

#### 68. `src/speech/words.h`, `src/speech/words.c` (Create)

*   **The word list** is written once:

    ```c
    #define SPEECH_WORDS(X) X(MULTIBALL) X(FIREBALL)
    ```

    It generates `typedef enum { SPEECH_NONE = -1, SPEECH_MULTIBALL, SPEECH_FIREBALL, SPEECH_WORD_COUNT } SpeechWord;` and the word names. `SPEECH_NONE` is first and negative, so `SPEECH_MULTIBALL` stays 0, arrays of `SPEECH_WORD_COUNT` entries are indexed directly by word, and the compiler gives the enum a signed type (range checks then don't trip `-Wtype-limits`).
*   `WordStep` holds:
    *   `PhonemeId phoneme`
    *   `int ms` (0 = the phoneme's normal length; otherwise 10–1000)
    *   `int pitch_pct` (pitch target, percent of base, 50–200; every step sets it)
    *   `int level_pct` (step level, 0–200, where 0 is silent; every step sets it)
    *   `int flags`: `enum { STEP_STRETCH = 1, STEP_GAP = 2 };`. `STEP_STRETCH` marks the "BALL" vowel and final L (scaled by `VOICE_STRETCH_PCT`). `STEP_GAP` marks the silence step before "BALL"; its length is `VOICE_GAP_MS` instead of `ms`.
*   `const WordStep* speech_word_steps(SpeechWord w, int* count);`
*   `const char* speech_word_name(SpeechWord w);`
*   `typedef struct { int step; const char* reason; } WordError;` and `bool speech_word_check(const WordStep* steps, int count, WordError* error);` (used by the tests).
    *   It rejects: an empty word or more than `SPEECH_MAX_STEPS` steps (`step` −1); a phoneme outside 0…`PH_COUNT − 1`; an `ms` outside 0 or 10–1000; a pitch outside 50–200; a level outside 0–200; unknown flag bits (`flags & ~3`); `STEP_GAP` on a phoneme other than SIL; a stop whose `ms` override is not greater than its `closure_ms`.
    *   `reason` is a string literal; `step` is the step's index. The shape matches `level_check` and `LevelError`. Range checks cast to `int` first.
*   **The two words** (starting values; the silence step keeps the previous step's pitch):

| MULTIBALL | ms | pitch_pct | level_pct | flags |
|---|---|---|---|---|
| M | 0 | 105 | 100 | |
| AH | 0 | 115 | 100 | |
| L | 0 | 110 | 80 | |
| T | 0 | 105 | 100 | |
| IY | 0 | 100 | 100 | |
| SIL | 0 | 100 | 0 | GAP |
| B | 0 | 100 | 100 | |
| AO | 0 | 95 | 100 | STRETCH |
| L | 0 | 85 | 80 | STRETCH |

| FIREBALL | ms | pitch_pct | level_pct | flags |
|---|---|---|---|---|
| F | 0 | 105 | 100 | |
| AH | 0 | 115 | 100 | |
| IY | 60 | 110 | 90 | |
| ER | 0 | 105 | 100 | |
| SIL | 0 | 105 | 0 | GAP |
| B | 0 | 100 | 100 | |
| AO | 0 | 95 | 100 | STRETCH |
| L | 0 | 85 | 80 | STRETCH |

The L steps use level 80 so the L is quieter than the vowels around it. With the defaults, MULTIBALL is 27,934 samples (1.27 s) plus an 8,599-sample tail (0.39 s), and FIREBALL is 27,118 samples (1.23 s) plus the tail.

#### 69. `src/speech/synth.h`, `src/speech/synth.c` (Create)

*   **The settings table:**
    *   `typedef enum { VP_PITCH, VP_SPEED, VP_HEAD, VP_BUZZ, VP_GLIDE, VP_FALL, VP_STRETCH, VP_HISS, VP_GAP, VP_ECHO, VP_ECHO_MS, VP_COUNT } VoiceParamId;`
    *   `typedef struct { const char* label; const char* define; int def, min, max, step; } VoiceParam;`
    *   `extern const VoiceParam VOICE_PARAMS[VP_COUNT];` in this order:

| Id | Label | Define | Default | Range, step | What it does |
|---|---|---|---|---|---|
| `VP_PITCH` | Pitch | `VOICE_PITCH_HZ` | 110 | 60–220, 5 | base pitch (Hz) |
| `VP_SPEED` | Speed | `VOICE_SPEED_PCT` | 80 | 50–150, 5 | speaking speed (percent); lower is slower |
| `VP_HEAD` | Head size | `VOICE_HEAD_PCT` | 100 | 70–130, 5 | scales f1–f3 (percent; not presence, not hiss); smaller sounds higher |
| `VP_BUZZ` | Buzz | `VOICE_BUZZ_PCT` | 30 | 0–100, 10 | 0 = pure sawtooth, 100 = pure narrow pulse |
| `VP_GLIDE` | Glide | `VOICE_GLIDE_MS` | 40 | 10–100, 5 | glide time between steps (ms) |
| `VP_FALL` | Pitch fall | `VOICE_FALL_PCT` | 30 | 0–60, 5 | pitch drop by the word's last sample (percent of the start) |
| `VP_STRETCH` | BALL stretch | `VOICE_STRETCH_PCT` | 180 | 100–300, 10 | length scale for `STEP_STRETCH` steps (percent) |
| `VP_HISS` | Hiss | `VOICE_HISS_PCT` | 100 | 0–200, 10 | hiss gain: scales all hiss, F and the T burst (percent) |
| `VP_GAP` | Gap before BALL | `VOICE_GAP_MS` | 40 | 0–150, 10 | length of the `STEP_GAP` silence (ms) |
| `VP_ECHO` | Echo | `VOICE_ECHO_PCT` | 35 | 0–80, 5 | echo feedback: each repeat is this percent as loud as the one before |
| `VP_ECHO_MS` | Echo delay | `VOICE_ECHO_MS` | 130 | 50–300, 10 | time between repeats (ms) |

*   **`typedef struct { int value[VP_COUNT]; } Voice;`** and `void voice_default(Voice* v);`, which fills it from the table's defaults.
*   **`int speech_word_length(SpeechWord w, const Voice* v);`** returns the word's full length in samples (word plus echo tail), even if it is over `SPEECH_MAX_SAMPLES`. The arithmetic is C `int` arithmetic (division truncates), per step:
    *   `ms` = `VOICE_GAP_MS` if `STEP_GAP`; else the step's `ms`, or the phoneme's if 0.
    *   `ms = ms * 100 / speed`; then, if `STEP_STRETCH`, `ms = ms * stretch / 100`.
    *   the step's samples = `ms * SPEECH_RATE / 1000`.
    *   a stop's closure = `(closure_ms * 100 / speed) * SPEECH_RATE / 1000` samples, at the start of the step, limited to the step's length.
    *   The word is the sum of the steps. The tail is `SPEECH_ECHO_TAIL * echo_ms * SPEECH_RATE / 1000` samples if Echo > 0, else 0.
    *   Speed scales the step lengths, the gap and the closures. The glide, the B rise, the T burst and the fades are fixed.
*   **`int speech_render(SpeechWord w, const Voice* v, int16_t* out, int max, bool* cut);`**
    *   `max` is clamped to `SPEECH_MAX_SAMPLES` (the project uses no `assert`). `n = min(speech_word_length(w, v), max)`. It sets `*cut` to whether `n` is below the full length, writes `out[0, n)`, and returns `n`. It never allocates.
    *   `synth.c` owns `static float work[SPEECH_MAX_SAMPLES]` and a static timeline of at most `SPEECH_MAX_STEPS` steps. Passes 1–4 work in `work[0, n)` only; pass 5 converts it to `out`.
    *   All synthesizer state (buzz phase, filter histories, noise generator) starts fresh on every call: phase and histories at 0, the noise at `SPEECH_NOISE_SEED`. All level and frequency arithmetic below is in `float`.
*   **The passes, in order:**
    1.  **Timeline.** Zero `work[0, n)`. For each step, its sample range from the arithmetic above, and its targets: f1–f3 × head / 100.0f; bw1–bw3; voice level × step level / 100.0f; hiss level × step level / 100.0f × hiss gain / 100.0f; pitch target. A SIL step keeps the previous step's formant, width and pitch targets.
    2.  **Generate, sample by sample:**
        *   **Glides.** Step 0 starts at its own targets. At each later step start, the formants, widths, voice level and hiss level move in a straight line from the previous step's *targets* to this step's targets over `VOICE_GLIDE_MS`, or the whole step if it is shorter.
        *   **Gates.** The level used is the glided level × a gate:
            *   voice gate: 0 during a SIL step and during a stop's closure; for a stop with voice > 0 (B), it rises in a straight line from 0 to 1 over `SPEECH_B_RISE_MS` after the closure; otherwise 1.
            *   hiss gate: 0 during a SIL step and during a stop's closure; for a stop with hiss > 0 (T), 1 for `SPEECH_T_BURST_MS` after the closure, then 0; otherwise 1.
        *   **The hiss band** jumps, without a glide: it takes the step's `hiss_hz` and `hiss_bw` when the step's hiss > 0, and otherwise keeps the last band used (so a hiss gliding out of F stays in F's band).
        *   **Filters.** Every `SPEECH_CTRL_BLOCK` samples, each filter is recalculated from its current frequency F and width BW, after applying the limits (`BW ≥ SPEECH_MIN_BW_HZ`, `F ≤ SPEECH_RATE × SPEECH_MAX_F_PCT / 100`). Each filter keeps its history across recalculations. Each is a two-pole resonator with fs = `SPEECH_RATE`:
            *   C = −e^(−2π·BW/fs)
            *   B = 2·e^(−π·BW/fs)·cos(2π·F/fs)
            *   A = 1 − B − C
            *   y[n] = A·x[n] + B·y[n−1] + C·y[n−2]
        *   **Pitch.** Within each step, the pitch moves in a straight line from the previous step's target to this step's target across the whole step (step 0 holds its own target). It is multiplied by a fall that goes in a straight line from 100 % at the word's first sample to (100 − fall) % at its last sample before the tail.
        *   **Buzz.** A phase in [0, 1) advances by pitch / fs per sample. Sawtooth = 2·phase − 1. Pulse = (1 if phase < `SPEECH_PULSE_PCT` / 100.0f, else 0) − `SPEECH_PULSE_PCT` / 100.0f. Buzz = sawtooth × (100 − buzz) / 100.0f + pulse × buzz / 100.0f.
        *   **Mix:** sample = presence(F3(F2(F1(buzz × voice level)))) + hiss filter(noise × hiss level). The noise is uniform in [−1, 1) from xorshift32. It is a separate copy from the one in `fx.c`, because `src/speech` can't use platform code.
    3.  **Echo.** With `delay = echo_ms * SPEECH_RATE / 1000`, for each i from `delay` to n − 1: `work[i] += work[i − delay] × echo / 100.0f`. With Echo 0 there is no tail.
    4.  **Fade.** The gain rises in a straight line from 0 at sample 0 over `SPEECH_FADE_MS × SPEECH_RATE / 1000` samples, and falls in a straight line to 0 at sample n − 1.
    5.  **Scale.** Find the largest absolute value in `work[0, n)`. If it is 0, write zeros. Otherwise write `work[i] × SPEECH_PEAK / peak`, rounded and clamped to −32768…32767, into `out[i]`.
*   **Determinism.** On a given build, the same word and voice give identical samples.
*   **Math.** `cosf`, `expf` and `float` only. Constants like π are written as `3.14159265f`; `M_PI` is a double and `-Wdouble-promotion` rejects it.

#### 70. `tools/speech_wav.c`, `Makefile`, `.gitignore` (Create, Modify)

*   **`tools/speech_wav.c`** renders every word with `voice_default` into `build/speech/<name>.wav`, with the name in lowercase (`tolower`): `multiball.wav`, `fireball.wav`. 16-bit mono WAV at `SPEECH_RATE`. A Mac-only tool.
*   **`Makefile`:**
    *   `ULIBS = -lm` before `include $(SDK)/C_API/buildsupport/common.mk`, so the device build links `cosf` and `expf` (common.mk's device link has no `-lm`; the Simulator link already has it). `synth.c` is in the device build from M11 on, through `SRC = $(wildcard src/*/*.c)`.
    *   `TEST_SRC` adds `src/speech/*.c`.
    *   The `test` target gets a second check after the existing one:

        ```make
        	@if grep -rnE '\b(malloc|calloc|realloc|free)[[:space:]]*\(' src/speech; then \
        		echo "error: allocation in src/speech (see CONVENTIONS.md rule 15)"; exit 1; \
        	fi
        ```
    *   A new target, added to `.PHONY`:

        ```make
        speech-wav:
        	mkdir -p build/speech
        	$(HOST_CC) $(HOST_FLAGS) $(wildcard src/speech/*.c) tools/speech_wav.c -o tools/speech_wav -lm
        	./tools/speech_wav
        ```
*   **`.gitignore`:** add `tools/speech_wav`. `build/` is already ignored.

#### 71. `tests/test_speech.c`, `tests/test_main.c` (Create, Modify)

*   **Phoneme data:** for every entry in `PHONEMES[]`: f1–f3 between 100 Hz and 45 % of `SPEECH_RATE`; widths at least `SPEECH_MIN_BW_HZ`; voice and hiss levels 0–200; `ms` 10–500; stops have 0 < `closure_ms` < `ms`, other kinds have `closure_ms` 0; hiss > 0 means `hiss_hz` 500–9000 and `hiss_bw` > 0.
*   **Word data:** every word passes `speech_word_check`. Made-up bad words fail with `error->step` set to the bad step's index and `error->reason` not NULL: an unknown phoneme, a pitch of 500, an unknown flag bit, `STEP_GAP` on a vowel, a T with `ms` 30, and 33 steps (`step` −1).
*   **Same output:** rendering the same word twice gives identical samples, including after rendering a longer word in between.
*   **Length, by hand-computed values** (`speech_word_length` and `speech_render`'s return value both match):
    *   MULTIBALL with Speed 100, Stretch 100, Gap 0, Echo 0: 16,756.
    *   The same with Speed 50: 33,516.
    *   MULTIBALL with the defaults: 36,533 (27,934 + 8,599 tail).
    *   FIREBALL with the defaults: 35,717 (27,118 + 8,599 tail).
    *   Echo 0 gives no tail.
*   **Level:** the peak equals `SPEECH_PEAK` (± 1), and the RMS is at least `SPEECH_PEAK` / 16.
*   **Fades:** the first and last samples are 0.
*   **Extremes:** every voice setting at its table minimum and maximum, one at a time, renders without a cut, with a peak of `SPEECH_PEAK` (± 1). The tests run under UBSan, which reports out-of-range float-to-integer conversions.
*   **A cut:** a `max` that is too small sets `cut`, returns `max`, and the last sample is 0.
*   **The settings table:** every default is within its range, and `VOICE_PARAMS` is in `VoiceParamId` order.
*   `test_main.c` calls `test_speech()`.

#### 72. `CONVENTIONS.md`, `CLAUDE.md` (Modify)

*   **Rule 2:** add `sample->newSampleFromData`, `sample->freeSample` and `sampleplayer->newPlayer` to the functions called only from `*_init`, with one exception: `speech_set_voice` may free and re-create the two samples. Only the debug Voice screen calls it, while the game is frozen.
*   **New rule 15:** "`src/speech/` is plain C, like the core: no `pd_api.h` and no `TEGEL_DEBUG`. It never allocates. It may use `cosf` and `expf`, because speech is not part of replays."
*   **`CLAUDE.md`:** the speech design under key documents; the current milestone.

**M11 exam.**

*   **Claude checks:** `make` and `make DEBUG=1` pass (Mac tests, Simulator and device builds). `make speech-wav` writes the WAV files, and Claude plays them to the author on the Mac.
*   **Author checks (on the Mac, told nothing about which file is which):**
    *   Which word is each file?
    *   Is it on the way to a pinball announcer robot? (Recorded for M13; not a pass condition.)
*   **Pass:** the author names both files right. Tuning happens on the device in M13.

### M12: The voice in the game

#### 73. `src/speech/announce.h`, `src/speech/announce.c` (Create)

The speaking rule, as pure functions the Mac tests can check. This is the only file in `src/speech/` that includes `core/types.h` (for `EventList` and `PowerKind`); its header includes it too.

*   `static const SpeechWord WORD_FOR_POWER[POWER_KIND_COUNT]`: `POWER_MULTIBALL` → `SPEECH_MULTIBALL`, `POWER_FIRE` → `SPEECH_FIREBALL`, every other kind → `SPEECH_NONE`. Adding a word for a capsule is one line here.
*   `SpeechWord speech_word_for_power(int power);` returns `SPEECH_NONE` if `power` is outside `POWER_NONE` to `POWER_KIND_COUNT − 1`, otherwise the table entry.
*   `SpeechWord speech_pick(const EventList* events);` returns the word of the last `EVENT_CAPSULE_CAUGHT` in the list whose `data` maps to a word, or `SPEECH_NONE`.
*   `bool speech_should_play(SpeechWord playing, SpeechWord caught);` returns true when `caught` is not `SPEECH_NONE` and differs from `playing`.

#### 74. `src/platform/speech.h`, `src/platform/speech.c` (Create)

*   **The API:**
    *   `void speech_init(void);`
    *   `void speech_frame(const Game* game, const EventList* events);`
    *   `void speech_play(SpeechWord w);` stops whatever plays and plays `w` from the start. It does not apply the rule.
    *   `void speech_stop(void);`
    *   `bool speech_set_voice(const Voice* v);` re-renders both words; returns true if either was cut. Debug use only.
    *   `bool speech_was_cut(void);` whether the last render of either word was cut.
*   **State:** `int16_t buffers[SPEECH_WORD_COUNT][SPEECH_MAX_SAMPLES]` and their lengths, one `AudioSample*` per word, one `SamplePlayer*`, `SpeechWord current` (the last word played, initially `SPEECH_NONE`) and the cut flag. With `SPEECH_ENABLED` 0, this state is left out and every function returns at once (`speech_was_cut` returns false).
*   **`speech_init`:**
    *   Renders both words with `voice_default`.
    *   Makes one sample per word, exactly the word's length: `newSampleFromData((uint8_t*)buffers[w], kSound16bitMono, SPEECH_RATE, length[w] * (int)sizeof(int16_t), 0)`. Creates the player with `sampleplayer->newPlayer`.
    *   In debug builds it logs the render time in milliseconds (`getCurrentTimeMilliseconds` before and after, not the frame timer) and any cut.
*   **`speech_play(w)`:** `stop(player)`, `setSample(player, sample[w])`, `play(player, 1, 1.0f)` (repeat 1 plays once; 0 would loop forever), `current = w`.
*   **`speech_frame`:**
    *   Returns at once if `game->settings.stress` is on.
    *   `playing = isPlaying(player) ? current : SPEECH_NONE`.
    *   `w = speech_pick(events)`; if `speech_should_play(playing, w)`, `speech_play(w)`.
*   **`speech_stop`:** stops the player.
*   **`speech_set_voice`:** stops the player; for each word, `freeSample` the old sample, re-render into the same buffer, and create a new sample of the new length, as in `speech_init`. It is called only from the Voice screen, while the game is frozen (CONVENTIONS rule 2 exception).

#### 75. `src/platform/main.c` (Modify)

*   `kEventInit`: `speech_init()` after `fx_init()`.
*   `kEventPause`: `speech_stop()`. Add a `kEventLock` case that calls `speech_stop()`.
*   `update`: `speech_frame(&game, &events)` right after `fx_frame`.

#### 76. `tests/test_speech.c`, `CLAUDE.md` (Modify)

No Mac test can play sound; the rule is tested through item 73:

*   `speech_word_for_power`: each `PowerKind`, plus −1 and `POWER_KIND_COUNT`.
*   `speech_pick`: no events; one M catch; M then U in one frame (MULTIBALL); M then F (FIREBALL); F then M (MULTIBALL); a U catch alone (none); a brick event between catches.
*   `speech_should_play`: (none, none) → false; (none, M) → true; (M, M) → false; (M, F) → true; (M, none) → false.

`CLAUDE.md`: the current milestone.

**M12 exam.**

*   **Claude checks:** `make` and `make DEBUG=1` pass. In the Simulator: catching an M and an F capsule speaks the word with the banner; Stress is silent; a logged check shows `isPlaying` turning false after the word's length (about 1.66 s with the defaults), not after 3 s.
*   **Author checks, on the device (`make install DEBUG=1`):**
    *   Does the word come with the banner?
    *   Can you tell MULTIBALL from FIREBALL without looking at the banner?
    *   During a multiball chain, does the word play once, without restarting on each catch?
    *   An F catch while MULTIBALL plays: is there an audible click when it switches to FIREBALL?
    *   Stress for 120 s: dropped frames, longest and average frame.
    *   Stress for 120 s with words playing, on a local uncommitted build where `speech_frame` skips its Stress check: dropped frames, longest and average frame.
*   **Pass:** yes to the first three; Goal 5's bar (no more dropped frames with words than without). If the switch clicks, Claude writes the short design for the fade (§9) before M13.

### M13: The Voice test screen, tuning and the device check

#### 77. `src/platform/voicetest.h`, `src/platform/voicetest.c` (Create)

*   **The API** exists in debug builds only; release builds get empty stubs, as in `debug.h` (`voicetest_active()` returns `false`; `voicetest_init` ignores its arguments):
    *   `void voicetest_init(LCDFont* small_font, LCDFont* game_font);`
    *   `bool voicetest_active(void);`
    *   `void voicetest_set_active(bool on);`
    *   `void voicetest_frame(void);`
*   **State:** the screen's own `Voice`, set with `voice_default` in `voicetest_init`; the selected row (Word when the screen first opens); the Word choice; a changed flag; the last word played (`SPEECH_NONE` at first); a hidden flag and a revealed flag; the cut flag (from `speech_was_cut()` at init).
*   **`voicetest_set_active(true)`:** resets the display (`pd->display->setOffset(0, 0)`, `setInverted(0)`), in case a shake or flash was running. **`voicetest_set_active(false)`:** does nothing if the screen isn't open; otherwise calls `speech_stop()` and marks the whole screen dirty (`pd->sprite->addDirtyRect(LCD_SCREEN_RECT)`) so the game's sprites are drawn again.
*   **The screen.** Each frame:
    *   `pd->graphics->clear(kColorBlack)`, `setFont(small_font)`, `setDrawMode(kDrawModeFillWhite)`.
    *   One line per row at x = 8, y = 4 + row × 14: the Word row, then one row per `VOICE_PARAMS` entry with its label and value, for example `> Pitch 110` with `>` on the selected row. Then `CUT` on its own line if the cut flag is set. With `SPEECH_ENABLED 0`, only `SPEECH OFF`.
    *   The Word row shows `MULTIBALL`, `FIREBALL`, or `?`. After a hidden word it shows `?` until B reveals it.
    *   Lines are built with `text_append` and `text_append_int`.
    *   Then `setDrawMode(kDrawModeCopy)` and `setFont(game_font)`, so the game draws in its own font again. It doesn't use sprites.
*   **Input.** It reads the buttons itself with `getButtonState`, acting on the "pushed" set. It ignores the crank.
*   **The controls:**
    *   Up and down move the marker; they stop at the first and last rows.
    *   Left and right change the Word row (wrapping through MULTIBALL, FIREBALL, `?`) or the selected value by its table step, clamped to its range. A changed value sets the changed flag.
    *   **A:** if the changed flag is set, `speech_set_voice`, store whether it was cut, `debug_skip_frame_timing()`, log the values, and clear the flag. Then the word: MULTIBALL or FIREBALL plays with `speech_play`. With `?`, the word is `getCurrentTimeMilliseconds() & 1`; it plays with `speech_play`, the hidden flag is set and the revealed flag cleared.
    *   **B:** if the hidden flag is set and the revealed flag is not, set the revealed flag (the Word row shows the word). Otherwise, if a word has been played, play it again with `speech_play`. If nothing has been played yet, nothing.
*   **Logging.** One `logToConsole` line per setting, in `config.h` form, for example `#define VOICE_PITCH_HZ 115`.

#### 78. `src/platform/debug.h`, `src/platform/debug.c` (Modify)

*   `LCDFont* debug_small_font(void);` returns the overlay's small font (Roobert 10 Bold, already loaded in `debug_init`).
*   The release branch of `debug.h` gets `static inline LCDFont* debug_small_font(void) { return NULL; }`.

#### 79. `src/platform/menu.c` (Modify)

*   `DEBUG_OPTIONS` becomes Normal, Overlay, Stress, Fast start, **Voice**; the enum gains `DEBUG_VOICE`; the `addOptionsMenuItem` count goes from 4 to 5.
*   `on_debug`: if the mode is `DEBUG_VOICE`, call `voicetest_set_active(true)` and return, leaving `stress`, `fast_start` and the overlay as they were (the overlay isn't drawn while the screen is open, because sprites aren't drawn). Otherwise call `voicetest_set_active(false)`, then do what it does today.
*   Selecting Voice does not change `Settings`, so recordings are unaffected.

#### 80. `src/platform/main.c` (Modify)

*   `kEventInit`: `voicetest_init(debug_small_font(), font)` after `debug_init` and `speech_init`.
*   `update`: if `voicetest_active()`, run `debug_frame_start()`, `voicetest_frame()` and `debug_frame_end(&game, &(GameInput){0})`, then return. Input, the game step, recording, `fx_frame`, `speech_frame`, `render_sync` and `drawFPS` are skipped, and the game state does not change.

#### 81. Documents (Modify)

The updates listed in §10:

*   `tegel.md`, `concepts_brief.md` (D7) and `powerups.md`
*   `CLAUDE.md`: key documents and the milestone
*   `README.md`: the voice, the Voice screen and `make speech-wav`

**M13 exam.**

*   **Claude checks:** `make` and `make DEBUG=1` pass. In the Simulator the Voice screen opens, changes a value, plays, shows and reveals the hidden word, logs the values, and returns to the game where it was, with the game's text in the game font.
*   **Author checks, on the device (`make install DEBUG=1`):**
    *   Tune the voice-wide settings on the Voice screen until you would answer yes to the announcer question below, then send Claude the values. Claude stores them as the defaults.
    *   Say if the M or the L still sounds wrong. Claude changes those phoneme values in code, in rounds of `make speech-wav` and `make install DEBUG=1`, until you are satisfied.
    *   The hidden word, until each word has come up 10 times; then again with Echo at 0. Report both tallies. If the Echo-0 tally is higher, lower Echo by 10 and repeat; stop when the echo tally is at least the dry tally, or Echo reaches 0.
    *   "Does it sound like a pinball machine's announcer robot?"
    *   A normal game of at least 120 s with Overlay on, catching at least two M and two F capsules: dropped frames.
    *   The start-up render time in the log.
*   **Pass:**
    *   at least 9 of 10 per word with the final echo
    *   yes to the announcer question (the author's judgment)
    *   0 dropped frames in the normal game
    *   start-up rendering under 1 s


--------------------------------------------------------------------------------

*Drafted with EGM*
