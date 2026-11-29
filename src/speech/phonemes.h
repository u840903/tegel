// Speech sounds (phonemes) and their starting values. Plain C, tested on the Mac.
// See docs/designs/speech.md, item 67.
#ifndef TEGEL_PHONEMES_H
#define TEGEL_PHONEMES_H

typedef enum {
	PH_SIL, PH_M, PH_AH, PH_L, PH_T, PH_IY, PH_B, PH_AO, PH_F, PH_ER,
	PH_EH, PH_Z, PH_N, PH_S, PH_AA, PH_P,
	PH_COUNT
} PhonemeId;

// Kind changes rendering only for PK_STOP and PK_SILENCE; the others are labels.
typedef enum { PK_SILENCE, PK_VOWEL, PK_NASAL, PK_LIQUID, PK_STOP, PK_FRICATIVE } PhonemeKind;

typedef struct {
	const char* name;
	PhonemeKind kind;
	int f1, f2, f3;         // formant frequencies (Hz)
	int bw1, bw2, bw3;      // formant widths (Hz)
	int voice;              // buzz level (percent)
	int hiss;               // hiss level (percent)
	int hiss_hz, hiss_bw;   // the hiss band (Hz). hiss_hz 0 with hiss > 0: the bypass, flat
	                        // noise with no band (Klatt's AB path, as for F); hiss_bw is then 0
	int ms;                 // normal length
	int closure_ms;         // stops only: silence at the start of the step, inside its length
} Phoneme;

extern const Phoneme PHONEMES[PH_COUNT];

#endif
