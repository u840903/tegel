// Tegel entry point: the bridge between the Playdate OS and the game.
// See docs/designs/tegel.md, Technical Plan §2.

#include "core/game.h"
#include "platform/debug.h"
#include "platform/bench.h"
#include "platform/fx.h"
#include "platform/input.h"
#include "platform/menu.h"
#include "platform/music.h"
#include "platform/pd.h"
#include "platform/render.h"
#include "platform/save.h"
#include "platform/sfx.h"
#include "platform/speech.h"
#include "platform/voicetest.h"
#ifdef TEGEL_PROMO
#include "promo/promo.h"
#endif

PlaydateAPI* pd = NULL;

static LCDFont* font = NULL;
// Game font: X-Men from idleberg/playdate-arcade-fonts (public domain, CC0).
// 8x8 pixels, capitals A-Z, digits and space only: all game text is in capitals.
static const char* const FONT_PATH = "fonts/X-Men";
static const char* const FALLBACK_FONT_PATH = "/System/Fonts/Asheville-Sans-14-Bold.pft";

static Game game;
static Settings menu_settings;
static EventList events;

static int update(void* userdata);

#ifdef _WINDLL
__declspec(dllexport)
#endif
int eventHandler(PlaydateAPI* playdate, PDSystemEvent event, uint32_t arg)
{
	(void)arg;

	switch (event) {
	case kEventInit: {
		pd = playdate;
		pd->display->setRefreshRate(50);

		const char* err = NULL;
		font = pd->graphics->loadFont(FONT_PATH, &err);
		if (font == NULL) {
			pd->system->logToConsole("font: %s not loaded (%s), using system font", FONT_PATH,
			                         err != NULL ? err : "unknown");
			font = pd->graphics->loadFont(FALLBACK_FONT_PATH, &err);
		}
		if (font == NULL)
			pd->system->error("Couldn't load font %s: %s", FALLBACK_FONT_PATH, err);
		pd->graphics->setFont(font);

		input_init();
		render_init(font);
		fx_init();
		speech_init();
		music_init();
		sfx_init();
		debug_init(font);
		voicetest_init(debug_small_font(), font);
		menu_init(&menu_settings);
		bench_init(&menu_settings);
#ifdef TEGEL_PROMO
		promo_reset(PROMO_TAKE);
#endif
		game_init(&game, 0, &menu_settings, save_read());

		pd->system->setUpdateCallback(update, NULL);
		break;
	}

	case kEventPause:
		speech_stop();
		debug_on_pause();
		break;

	case kEventLock:
		speech_stop();
		break;

	case kEventResume:
		// Cranking done while the system menu was open must not move the paddle.
		input_discard_next_crank();
		debug_on_resume();
		break;

	case kEventTerminate:
		debug_on_terminate();
		break;

	default:
		break;
	}

	return 0;
}

#ifndef TEGEL_PROMO
// Save the high score when a game ends with a new best.
static void save_on_game_end(const Game* g, const EventList* ev)
{
	for (int i = 0; i < ev->count; i++) {
		if (ev->items[i].type == EVENT_GAME_ENDED && g->new_high_score) {
			save_write(g->high_score);
			debug_skip_frame_timing();
			return;
		}
	}
}
#endif

static int update(void* userdata)
{
	(void)userdata;
	debug_frame_start();

	// The Voice test screen (debug builds) replaces the game; the game stays as it was.
	if (voicetest_active()) {
		static const GameInput NO_INPUT;
		music_silence();   // the voice is tuned by ear; music would cover it
		voicetest_frame();
		debug_frame_end(&game, &NO_INPUT);
		return 1;
	}

	GameInput input;
	input_read(&input);
	bench_input(&game, &input);

	game_set_menu_settings(&game, &menu_settings);
#ifdef TEGEL_PROMO
	// Promo build: the game plays its staged scene by itself; the buttons do
	// nothing and the high score is never saved.
	promo_frame(&game, &events);
#else
	debug_before_step(&game, &input, &menu_settings);
	game_step(&game, &input, &events);
	debug_after_step(&game, &events);
	save_on_game_end(&game, &events);
#endif

	bench_mark(BENCH_CORE);
	fx_frame(&game, &events);
	bench_mark(BENCH_FX);
	speech_frame(&game, &events);
	music_frame(&game);
	sfx_frame(&events);
	sfx_screens(&game);
	bench_mark(BENCH_AUDIO);
	render_sync(&game);
#ifdef TEGEL_DEBUG
	pd->system->drawFPS(380, 0);   // debug builds only
#endif
	debug_frame_end(&game, &input);
	bench_mark(BENCH_END);
	bench_frame_end(&game);

	return 1;
}
