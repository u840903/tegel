#include "platform/menu.h"

#include "platform/debug.h"
#include "platform/music.h"
#include "platform/pd.h"
#include "platform/voicetest.h"

static Settings* target = NULL;
static PDMenuItem* sensitivity_item = NULL;
static PDMenuItem* music_item = NULL;

static void on_music(void* userdata)
{
	(void)userdata;
	music_set_enabled(pd->system->getMenuItemValue(music_item) != 0);
}

static const char* SENSITIVITY_OPTIONS[] = { "Low", "Mid", "High" };

static void on_sensitivity(void* userdata)
{
	(void)userdata;
	target->sensitivity = (uint8_t)pd->system->getMenuItemValue(sensitivity_item);
}

#ifdef TEGEL_DEBUG
static PDMenuItem* debug_item = NULL;

// Overlay, Stress and Fast start all show the overlay. Voice replaces the game
// with the Voice test screen and leaves the other settings as they were.
static const char* DEBUG_OPTIONS[] = { "Normal", "Overlay", "Stress", "Fast start", "Voice" };
enum { DEBUG_NORMAL, DEBUG_OVERLAY, DEBUG_STRESS, DEBUG_FAST_START, DEBUG_VOICE, DEBUG_OPTION_COUNT };

static void on_debug(void* userdata)
{
	(void)userdata;
	int mode = pd->system->getMenuItemValue(debug_item);
	if (mode == DEBUG_VOICE) {
		voicetest_set_active(true);
		return;
	}
	voicetest_set_active(false);
	target->fast_start = (mode == DEBUG_FAST_START);
	target->stress = (mode == DEBUG_STRESS);
	debug_set_overlay(mode != DEBUG_NORMAL);
}
#endif

void menu_init(Settings* settings)
{
	target = settings;

	sensitivity_item = pd->system->addOptionsMenuItem("Sensitivity", SENSITIVITY_OPTIONS, 3,
	                                                  on_sensitivity, NULL);
	pd->system->setMenuItemValue(sensitivity_item, SENS_DEFAULT_INDEX);
	settings->sensitivity = SENS_DEFAULT_INDEX;

	music_item = pd->system->addCheckmarkMenuItem("Music", 1, on_music, NULL);

#ifdef TEGEL_DEBUG
	debug_item = pd->system->addOptionsMenuItem("Debug", DEBUG_OPTIONS, DEBUG_OPTION_COUNT, on_debug, NULL);
	settings->fast_start = false;
	settings->stress = false;
#endif
}
