// Mac tests for the high score save format (Goal 6).
#include "test.h"

#include <string.h>

#include "core/save_format.h"

static int decode_text(const char* text)
{
	return save_decode(text, strlen(text));
}

static void test_round_trip(void)
{
	static const int SCORES[] = { 0, 1, 10, 1130, 98765, SAVE_MAX_SCORE };
	for (size_t i = 0; i < sizeof(SCORES) / sizeof(SCORES[0]); i++) {
		char buf[SAVE_MAX_BYTES];
		int len = save_encode(SCORES[i], buf, sizeof(buf));
		CHECK(len > 0);
		CHECK(buf[len - 1] == '\n');
		CHECK(save_decode(buf, (size_t)len) == SCORES[i]);
	}
	char buf[SAVE_MAX_BYTES];
	CHECK(save_encode(-1, buf, sizeof(buf)) == 0);
	CHECK(save_encode(SAVE_MAX_SCORE + 1, buf, sizeof(buf)) == 0);
	CHECK(save_encode(5, buf, 10) == 0);
}

static void test_bad_saves_give_zero(void)
{
	char good[SAVE_MAX_BYTES];
	int len = save_encode(4520, good, sizeof(good));
	CHECK(decode_text(good) == 4520);

	// Every single changed character is caught.
	int caught = 0;
	for (int i = 0; i < len - 1; i++) {
		char bad[SAVE_MAX_BYTES];
		memcpy(bad, good, (size_t)len + 1);
		bad[i] = (bad[i] == '7') ? '8' : '7';
		if (save_decode(bad, (size_t)len) == 0)
			caught++;
	}
	CHECK(caught == len - 1);

	// Cut short at every length.
	int cut_caught = 0;
	for (int n = 0; n < len - 1; n++)
		if (save_decode(good, (size_t)n) == 0)
			cut_caught++;
	CHECK(cut_caught == len - 1);

	// Without the line ending is fine; with Windows line ending too.
	CHECK(save_decode(good, (size_t)len - 1) == 4520);

	CHECK(save_decode(NULL, 0) == 0);
	CHECK(decode_text("") == 0);
	CHECK(decode_text("hello") == 0);
	CHECK(decode_text("TEGEL 2 4520 123\n") == 0);
	CHECK(decode_text("TEGEL 1 -5 123\n") == 0);
	CHECK(decode_text("TEGEL 1 99999999999 123\n") == 0);
	CHECK(decode_text("TEGEL 1 4520\n") == 0);
	CHECK(decode_text("TEGEL 1 4520 99999999999999\n") == 0);

	char extra[SAVE_MAX_BYTES + 8];
	memcpy(extra, good, (size_t)len);
	memcpy(extra + len, "junk", 5);
	CHECK(decode_text(extra) == 0);

	char crlf[SAVE_MAX_BYTES + 2];
	memcpy(crlf, good, (size_t)len - 1);
	crlf[len - 1] = '\r';
	crlf[len] = '\n';
	CHECK(save_decode(crlf, (size_t)len + 1) == 4520);

	// Binary garbage of the maximum length.
	char junk[SAVE_MAX_BYTES];
	for (int i = 0; i < SAVE_MAX_BYTES; i++)
		junk[i] = (char)(i * 37 + 11);
	CHECK(save_decode(junk, sizeof(junk)) == 0);
}

void test_save_format(void)
{
	test_round_trip();
	test_bad_saves_give_zero();
}
