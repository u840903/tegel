#include "core/save_format.h"

#include <stdbool.h>
#include <stdint.h>

static const char PREFIX[] = "TEGEL ";

// FNV-1a over the text before the checksum.
static uint32_t text_hash(const char* s, size_t n)
{
	uint32_t h = 2166136261u;
	for (size_t i = 0; i < n; i++) {
		h ^= (uint8_t)s[i];
		h *= 16777619u;
	}
	return h;
}

// Append the decimal digits of v at buf[pos]. Returns the new position, or 0 if out of room.
static size_t put_uint(char* buf, size_t len, size_t pos, uint32_t v)
{
	char tmp[10];
	int n = 0;
	do {
		tmp[n++] = (char)('0' + v % 10u);
		v /= 10u;
	} while (v > 0u);
	if (pos + (size_t)n >= len)
		return 0;
	while (n > 0)
		buf[pos++] = tmp[--n];
	return pos;
}

int save_encode(int high_score, char* buf, size_t len)
{
	if (high_score < 0 || high_score > SAVE_MAX_SCORE || len < SAVE_MAX_BYTES)
		return 0;

	size_t pos = 0;
	for (size_t i = 0; PREFIX[i] != '\0'; i++)
		buf[pos++] = PREFIX[i];
	pos = put_uint(buf, len, pos, SAVE_VERSION);
	buf[pos++] = ' ';
	pos = put_uint(buf, len, pos, (uint32_t)high_score);
	uint32_t hash = text_hash(buf, pos);
	buf[pos++] = ' ';
	pos = put_uint(buf, len, pos, hash);
	buf[pos++] = '\n';
	buf[pos] = '\0';
	return (int)pos;
}

// Read decimal digits at buf[*pos] (1 to max_digits of them). False if none or too many.
static bool get_uint(const char* buf, size_t len, size_t* pos, int max_digits, uint32_t* out)
{
	uint32_t v = 0;
	int n = 0;
	while (*pos < len && buf[*pos] >= '0' && buf[*pos] <= '9') {
		if (n == max_digits)
			return false;
		uint32_t digit = (uint32_t)(buf[*pos] - '0');
		if (v > (UINT32_MAX - digit) / 10u)
			return false;
		v = v * 10u + digit;
		(*pos)++;
		n++;
	}
	*out = v;
	return n > 0;
}

static bool expect(const char* buf, size_t len, size_t* pos, char c)
{
	if (*pos >= len || buf[*pos] != c)
		return false;
	(*pos)++;
	return true;
}

int save_decode(const char* buf, size_t len)
{
	if (buf == NULL || len == 0 || len > SAVE_MAX_BYTES)
		return 0;

	size_t pos = 0;
	for (size_t i = 0; PREFIX[i] != '\0'; i++)
		if (!expect(buf, len, &pos, PREFIX[i]))
			return 0;

	uint32_t version, score, checksum;
	if (!get_uint(buf, len, &pos, 3, &version) || version != SAVE_VERSION)
		return 0;
	if (!expect(buf, len, &pos, ' '))
		return 0;
	if (!get_uint(buf, len, &pos, 9, &score) || score > SAVE_MAX_SCORE)
		return 0;
	size_t hashed = pos;
	if (!expect(buf, len, &pos, ' '))
		return 0;
	if (!get_uint(buf, len, &pos, 10, &checksum))
		return 0;

	// Only an optional line ending may follow.
	if (pos < len && buf[pos] == '\r') pos++;
	if (pos < len && buf[pos] == '\n') pos++;
	if (pos != len)
		return 0;

	if (checksum != text_hash(buf, hashed))
		return 0;
	return (int)score;
}
