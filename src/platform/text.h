// Small text helpers that never allocate (formatString does, so it's banned
// outside *_init; see CONVENTIONS.md rule 2).
#ifndef TEGEL_TEXT_H
#define TEGEL_TEXT_H

// Write an integer into buf (at least 12 bytes). Returns buf.
const char* text_int(int value, char* buf);

// Append src to the string in dst, which holds cap bytes in total. Returns dst.
char* text_append(char* dst, int cap, const char* src);

// Append an integer. Returns dst.
char* text_append_int(char* dst, int cap, int value);

#endif
