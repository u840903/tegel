// Tegel entry point: the bridge between the Playdate OS and the game.
// See docs/designs/tegel.md, Detailed Implementation Plan item 7.

#include <string.h>

#include "pd_api.h"

static PlaydateAPI* pd = NULL;
static LCDFont* font = NULL;

static const char* const FONT_PATH = "/System/Fonts/Asheville-Sans-14-Bold.pft";
static const char* const TITLE = "Tegel";

static int update(void* userdata);

#ifdef _WINDLL
__declspec(dllexport)
#endif
int eventHandler(PlaydateAPI* playdate, PDSystemEvent event, uint32_t arg)
{
	(void)arg;

	if (event == kEventInit)
	{
		pd = playdate;
		pd->display->setRefreshRate(50);

		const char* err = NULL;
		font = pd->graphics->loadFont(FONT_PATH, &err);
		if (font == NULL)
			pd->system->error("Couldn't load font %s: %s", FONT_PATH, err);
		pd->graphics->setFont(font);

		pd->system->setUpdateCallback(update, NULL);
	}

	return 0;
}

static int update(void* userdata)
{
	(void)userdata;

	pd->graphics->clear(kColorWhite);

	int width = pd->graphics->getTextWidth(font, TITLE, strlen(TITLE), kASCIIEncoding, 0);
	pd->graphics->drawText(TITLE, strlen(TITLE), kASCIIEncoding,
	                       (LCD_COLUMNS - width) / 2, (LCD_ROWS - 16) / 2);

	pd->system->drawFPS(0, 0);

	return 1;
}
