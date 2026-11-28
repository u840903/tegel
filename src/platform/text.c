#include "platform/text.h"

const char* text_int(int value, char* buf)
{
	char tmp[12];
	int n = 0;
	unsigned int v = value < 0 ? 0u - (unsigned int)value : (unsigned int)value;
	do {
		tmp[n++] = (char)('0' + v % 10u);
		v /= 10u;
	} while (v > 0u && n < 11);
	int pos = 0;
	if (value < 0)
		buf[pos++] = '-';
	for (int i = 0; i < n; i++)
		buf[pos++] = tmp[n - 1 - i];
	buf[pos] = '\0';
	return buf;
}

char* text_append(char* dst, int cap, const char* src)
{
	int len = 0;
	while (len < cap - 1 && dst[len] != '\0')
		len++;
	while (len < cap - 1 && *src != '\0')
		dst[len++] = *src++;
	dst[len] = '\0';
	return dst;
}

char* text_append_int(char* dst, int cap, int value)
{
	char buf[13];
	return text_append(dst, cap, text_int(value, buf));
}
