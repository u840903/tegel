// Runs every test group and exits non-zero on any failure.
#include "test.h"

int test_failures = 0;
int test_checks = 0;

// M0 placeholder. Replaced by real test groups from M1 on.
static void test_placeholder(void)
{
	CHECK(1 + 1 == 2);
}

int main(void)
{
	test_placeholder();

	printf("%d checks, %d failures\n", test_checks, test_failures);
	return test_failures == 0 ? 0 : 1;
}
