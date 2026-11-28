// Minimal Mac test helpers. No external test library.
#ifndef TEGEL_TEST_H
#define TEGEL_TEST_H

#include <stdio.h>

extern int test_failures;
extern int test_checks;

#define CHECK(cond)                                                        \
	do {                                                                   \
		test_checks++;                                                     \
		if (!(cond)) {                                                     \
			test_failures++;                                               \
			fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__,         \
			        __LINE__, #cond);                                      \
		}                                                                  \
	} while (0)

#endif
