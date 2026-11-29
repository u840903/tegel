#include "platform/voicetest.h"

#ifdef TEGEL_DEBUG

#include <string.h>

#include "config.h"
#include "platform/debug.h"
#include "platform/pd.h"
#include "platform/speech.h"
#include "platform/text.h"
#include "speech/synth.h"

#define ROW_X       8
#define ROW_Y       4
#define ROW_H       14
#define ROW_COUNT   (1 + VP_COUNT)   // the Word row, then one per voice setting
#define LINE_LEN    48

// The Word row: the two words, then the hidden random word.
#define WORD_HIDDEN SPEECH_WORD_COUNT
#define WORD_CHOICES (SPEECH_WORD_COUNT + 1)

static LCDFont* small_font;
static LCDFont* game_font;
static bool active;

static Voice voice;
static int row;              // 0 = Word, 1 + VoiceParamId for the settings
static int word_choice;      // SpeechWord, or WORD_HIDDEN
static bool changed;         // a setting changed since the last render
static SpeechWord last_word = SPEECH_NONE;
static bool hidden;          // the last word was played hidden
static bool revealed;        // ...and B has shown it
static bool cut;

void voicetest_init(LCDFont* small, LCDFont* game)
{
	small_font = small;
	game_font = game;
	voice_default(&voice);
	row = 0;
	word_choice = SPEECH_MULTIBALL;
	cut = speech_was_cut();
}

bool voicetest_active(void)
{
	return active;
}

void voicetest_set_active(bool on)
{
	if (on == active)
		return;
	active = on;
	if (on) {
		// In case a screen shake or a flash was running.
		pd->display->setOffset(0, 0);
		pd->display->setInverted(0);
	} else {
		speech_stop();
		pd->sprite->addDirtyRect(LCD_SCREEN_RECT);   // the game's sprites draw again
	}
}

static void log_values(void)
{
	for (int i = 0; i < VP_COUNT; i++)
		pd->system->logToConsole("#define %s %d", VOICE_PARAMS[i].define, voice.value[i]);
}

static void change(int dir)
{
	if (row == 0) {
		word_choice = (word_choice + dir + WORD_CHOICES) % WORD_CHOICES;
		return;
	}
	const VoiceParam* p = &VOICE_PARAMS[row - 1];
	int* value = &voice.value[row - 1];
	int next = *value + dir * p->step;
	if (next < p->min)
		next = p->min;
	if (next > p->max)
		next = p->max;
	if (next != *value) {
		*value = next;
		changed = true;
	}
}

static void press_a(void)
{
	if (changed) {
		cut = speech_set_voice(&voice);
		debug_skip_frame_timing();   // a re-render takes far longer than a frame
		log_values();
		changed = false;
	}
	if (word_choice == WORD_HIDDEN) {
		last_word = (SpeechWord)(pd->system->getCurrentTimeMilliseconds() % (unsigned)SPEECH_WORD_COUNT);
		hidden = true;
		revealed = false;
	} else {
		last_word = (SpeechWord)word_choice;
		hidden = false;
	}
	speech_play(last_word);
}

static void press_b(void)
{
	if (hidden && !revealed) {
		revealed = true;
		return;
	}
	if (last_word != SPEECH_NONE)
		speech_play(last_word);
}

static void handle_input(void)
{
	PDButtons current, pushed, released;
	pd->system->getButtonState(&current, &pushed, &released);
	if (pushed & kButtonUp && row > 0)
		row--;
	if (pushed & kButtonDown && row < ROW_COUNT - 1)
		row++;
	if (pushed & kButtonLeft)
		change(-1);
	if (pushed & kButtonRight)
		change(1);
	if (!SPEECH_ENABLED)
		return;
	if (pushed & kButtonA)
		press_a();
	if (pushed & kButtonB)
		press_b();
}

static void draw_line(const char* text, int line)
{
	pd->graphics->drawText(text, strlen(text), kASCIIEncoding, ROW_X, ROW_Y + line * ROW_H);
}

static void word_row_text(char* line)
{
	text_append(line, LINE_LEN, "Word ");
	if (word_choice != WORD_HIDDEN) {
		text_append(line, LINE_LEN, speech_word_name((SpeechWord)word_choice));
		return;
	}
	text_append(line, LINE_LEN, "?");
	if (hidden && revealed) {
		text_append(line, LINE_LEN, "  was ");
		text_append(line, LINE_LEN, speech_word_name(last_word));
	}
}

static void draw(void)
{
	pd->graphics->clear(kColorBlack);
	pd->graphics->setFont(small_font);
	pd->graphics->setDrawMode(kDrawModeFillWhite);

	if (!SPEECH_ENABLED) {
		draw_line("SPEECH OFF", 0);
	} else {
		char line[LINE_LEN];
		for (int r = 0; r < ROW_COUNT; r++) {
			line[0] = '\0';
			text_append(line, LINE_LEN, r == row ? "> " : "   ");
			if (r == 0) {
				word_row_text(line);
			} else {
				text_append(line, LINE_LEN, VOICE_PARAMS[r - 1].label);
				text_append(line, LINE_LEN, " ");
				text_append_int(line, LINE_LEN, voice.value[r - 1]);
			}
			draw_line(line, r);
		}
		if (cut)
			draw_line("CUT: a word is longer than its buffer", ROW_COUNT);
		draw_line("A play   B again / show   Left Right change", ROW_COUNT + 2);
	}

	pd->graphics->setDrawMode(kDrawModeCopy);
	pd->graphics->setFont(game_font);
}

void voicetest_frame(void)
{
	handle_input();
	draw();
}

#endif
