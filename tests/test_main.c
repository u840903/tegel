// Runs every test group and exits non-zero on any failure.
#include "test.h"

int test_failures = 0;
int test_checks = 0;

void test_physics(void);

int main(void)
{
	test_physics();

	printf("%d checks, %d failures\n", test_checks, test_failures);
	return test_failures == 0 ? 0 : 1;
}
