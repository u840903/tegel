// Runs every test group and exits non-zero on any failure.
#include "test.h"

int test_failures = 0;
int test_checks = 0;

void test_physics(void);
void test_level(void);
void test_game(void);
void test_replay(void);
void test_save_format(void);
void test_speech(void);

int main(void)
{
	test_physics();
	test_level();
	test_game();
	test_replay();
	test_save_format();
	test_speech();

	printf("%d checks, %d failures\n", test_checks, test_failures);
	return test_failures == 0 ? 0 : 1;
}
