#include "platform/save.h"

#include "core/save_format.h"
#include "platform/pd.h"

static const char* const SAVE_FILE = "save.dat";
static const char* const TEMP_FILE = "save.tmp";

int save_read(void)
{
	SDFile* file = pd->file->open(SAVE_FILE, kFileReadData);
	if (file == NULL)
		return 0;   // no save yet

	char buf[SAVE_MAX_BYTES + 1];
	int n = pd->file->read(file, buf, sizeof(buf));
	pd->file->close(file);
	if (n <= 0 || n > SAVE_MAX_BYTES) {
		pd->system->logToConsole("save: %s unreadable or too long, high score 0", SAVE_FILE);
		return 0;
	}

	int score = save_decode(buf, (size_t)n);
	if (score == 0)
		pd->system->logToConsole("save: %s damaged or zero, high score 0", SAVE_FILE);
	return score;
}

void save_write(int high_score)
{
	char buf[SAVE_MAX_BYTES];
	int len = save_encode(high_score, buf, sizeof(buf));
	if (len == 0) {
		pd->system->logToConsole("save: can't encode %d", high_score);
		return;
	}

	SDFile* file = pd->file->open(TEMP_FILE, kFileWrite);
	if (file == NULL) {
		pd->system->logToConsole("save: can't open %s: %s", TEMP_FILE, pd->file->geterr());
		return;
	}
	int written = pd->file->write(file, buf, (unsigned int)len);
	if (written != len) {
		pd->system->logToConsole("save: write failed: %s", pd->file->geterr());
		pd->file->close(file);
		return;
	}
	if (pd->file->close(file) != 0) {
		pd->system->logToConsole("save: close failed: %s", pd->file->geterr());
		return;
	}
	if (pd->file->rename(TEMP_FILE, SAVE_FILE) != 0) {
		pd->system->logToConsole("save: rename failed: %s", pd->file->geterr());
		return;
	}
	pd->system->logToConsole("save: high score %d saved", high_score);
}
