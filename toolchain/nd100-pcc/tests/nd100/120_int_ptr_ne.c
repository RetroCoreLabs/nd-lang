/*
 * Test: integer pointer != comparison bug (Fix #43)
 * Bug: ldd instruction loads A from X+0 and D from X+1 when only one word needed
 * Exposed by: comparing int pointers with != operator
 * Fix: NEVER(RegD) constraint prevents RegD allocation in INAREG UMUL template
 *
 * This test exercises both matching and mismatching pointer dereferences.
 * With the bug, mismatches would be reported as "equal", returning wrong exit code.
 */

static int
compare_int_ptrs(a, b)
	int *a;
	int *b;
{
	if (*a != *b)
		return 1;
	return 0;
}

int
main()
{
	int x = 100;
	int y = 100;
	int z = 200;

	/* Test 1: matching values (should return 0) */
	if (compare_int_ptrs(&x, &y) != 0)
		return 1;

	/* Test 2: mismatching values (should return 0 - function returns 1) */
	if (compare_int_ptrs(&x, &z) != 1)
		return 2;

	return 0;
}
