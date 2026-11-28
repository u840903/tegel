// Loading the author's art from Source/images/. Call only from *_init.
// A missing or wrong file is logged and NULL is returned, so the caller keeps
// its placeholder.
#ifndef TEGEL_ART_H
#define TEGEL_ART_H

#include "platform/pd.h"

LCDBitmap* art_load(const char* path);

// An image table with at least min_frames frames.
LCDBitmapTable* art_load_table(const char* path, int min_frames);

#endif
