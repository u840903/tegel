#include "speech/phonemes.h"

// Male averages from Peterson & Barney (1952) and Klatt (1980); M's F1 is
// raised to 350 Hz for the small speaker. Starting values, tuned by ear.
const Phoneme PHONEMES[PH_COUNT] = {
	//            name  kind          f1   f2    f3    bw1 bw2 bw3  voice hiss hiss_hz hiss_bw ms  closure
	[PH_SIL] = { "SIL", PK_SILENCE,   500, 1500, 2500, 60, 90, 150, 0,    0,   0,      0,      50,  0 },
	[PH_M]   = { "M",   PK_NASAL,     350, 1100, 2200, 80, 200, 300, 70,  0,   0,      0,      80,  0 },
	[PH_AH]  = { "AH",  PK_VOWEL,     640, 1190, 2390, 80, 90, 150, 100,  0,   0,      0,      90,  0 },
	[PH_L]   = { "L",   PK_LIQUID,    400, 900,  2800, 80, 100, 200, 80,  0,   0,      0,      90,  0 },
	[PH_T]   = { "T",   PK_STOP,      400, 1600, 2600, 80, 120, 200, 0,   100, 4000,   2000,   70,  40 },
	[PH_IY]  = { "IY",  PK_VOWEL,     270, 2290, 3010, 60, 90, 150, 100,  0,   0,      0,      100, 0 },
	[PH_B]   = { "B",   PK_STOP,      300, 900,  2200, 80, 120, 200, 100, 0,   0,      0,      60,  40 },
	[PH_AO]  = { "AO",  PK_VOWEL,     570, 840,  2410, 80, 90, 150, 100,  0,   0,      0,      180, 0 },
	[PH_F]   = { "F",   PK_FRICATIVE, 400, 1400, 2500, 80, 120, 200, 0,   120, 4500,   3000,   130, 0 },
	[PH_ER]  = { "ER",  PK_LIQUID,    490, 1350, 1690, 80, 100, 120, 100, 0,   0,      0,      120, 0 },
};
