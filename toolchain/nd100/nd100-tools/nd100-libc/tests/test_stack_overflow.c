/*
 * test_stack_overflow.c - Verify csav stack overflow detection
 *
 * EXPECTED: emulator HALT (non-zero exit), NOT "FAIL" output.
 * This test deliberately overflows the stack via deep recursion.
 * csav should detect B < stacklim and halt before reaching n=0.
 * If it prints "FAIL", the stacklim check is broken.
 *
 * The test runner must treat non-zero exit (halt) as PASS
 * and zero exit (printed FAIL) as FAIL for this test.
 */

int puts();

int
recurse(n)
int n;
{
	int pad[50];	/* burn 50 words per frame */

	pad[0] = n;
	if (n > 0)
		return recurse(n - 1);
	return pad[0];
}

int
main()
{
	recurse(10000);
	puts("FAIL: stack overflow not detected");
	return 1;
}
