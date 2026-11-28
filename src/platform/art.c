#include "platform/art.h"

LCDBitmap* art_load(const char* path)
{
	const char* err = NULL;
	LCDBitmap* bitmap = pd->graphics->loadBitmap(path, &err);
	if (bitmap == NULL)
		pd->system->logToConsole("art: %s not loaded (%s), using placeholder", path,
		                         err != NULL ? err : "unknown");
	return bitmap;
}

LCDBitmapTable* art_load_table(const char* path, int min_frames)
{
	const char* err = NULL;
	LCDBitmapTable* table = pd->graphics->loadBitmapTable(path, &err);
	if (table == NULL) {
		pd->system->logToConsole("art: %s not loaded (%s), using placeholder", path,
		                         err != NULL ? err : "unknown");
		return NULL;
	}
	int count = 0;
	pd->graphics->getBitmapTableInfo(table, &count, NULL);
	if (count < min_frames) {
		pd->system->logToConsole("art: %s has %d frames, needs %d, using placeholder", path,
		                         count, min_frames);
		pd->graphics->freeBitmapTable(table);
		return NULL;
	}
	return table;
}
