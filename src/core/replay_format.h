// Input recording and its file format. Pure C, used by the game (debug builds),
// the Mac replay tool and the tests. See docs/designs/tegel.md, Technical Plan §12.
#ifndef TEGEL_REPLAY_FORMAT_H
#define TEGEL_REPLAY_FORMAT_H

#include <stddef.h>

#include "core/types.h"

#define REPLAY_VERSION          3   // 3: power-up kinds on bricks and capsules, new Level 1
#define REPLAY_MAX_FRAMES       30000   // 10 minutes at 50 fps
#define REPLAY_CHECKSUM_EVERY   250     // one checksum after every 250th step
#define REPLAY_MAX_CHECKSUMS    (REPLAY_MAX_FRAMES / REPLAY_CHECKSUM_EVERY)
#define REPLAY_MAX_SETTINGS     64      // menu changes per recording
#define REPLAY_COMMIT_LEN       16      // git commit text, NUL-padded

// The menu settings in force from `frame` on.
typedef struct {
	uint32_t frame;
	Settings settings;
} SettingsChange;

// A recording starts on the frame where A is pressed on the title screen.
// Replay: game_init(level, settings[0], high_score), then for each frame apply
// any settings change for that frame and call game_step with that frame's input.
typedef struct {
	char commit[REPLAY_COMMIT_LEN];
	uint8_t level;
	int32_t high_score;
	uint16_t settings_count;
	SettingsChange settings[REPLAY_MAX_SETTINGS];
	uint32_t frame_count;
	GameInput frames[REPLAY_MAX_FRAMES];
	uint32_t checksum_count;
	uint32_t checksums[REPLAY_MAX_CHECKSUMS];
	bool full;   // stopped early because a limit was reached
} Recording;

// Largest encoded size, for a fixed output buffer.
#define REPLAY_MAX_BYTES (4 + 2 + REPLAY_COMMIT_LEN + 1 + 4 + 2 + REPLAY_MAX_SETTINGS * 6 + \
                          4 + REPLAY_MAX_FRAMES * 3 + 4 + REPLAY_MAX_CHECKSUMS * 4)

// Convert a crank change in degrees to whole hundredths, rounded, clamped to ±32767.
int16_t crank_to_hundredths(float degrees);

// Hash of the game state, field by field. Equal states give equal hashes.
uint32_t game_checksum(const Game* game);

// Start a new recording.
void recording_start(Recording* rec, const char* commit, int level, int high_score,
                     const Settings* menu);

// Add one frame's input, recording the menu settings if they changed.
// Call before game_step. Returns false once the recording is full.
bool recording_add_frame(Recording* rec, const GameInput* input, const Settings* menu);

// Call after game_step: adds a checksum after every REPLAY_CHECKSUM_EVERY-th step.
void recording_after_step(Recording* rec, const Game* game);

// Encode into out (little-endian). Returns the number of bytes, or 0 if cap is too small.
size_t recording_encode(const Recording* rec, uint8_t* out, size_t cap);

// Decode. Returns false and sets *error on bad data.
bool recording_decode(const uint8_t* data, size_t len, Recording* rec, const char** error);

#endif
