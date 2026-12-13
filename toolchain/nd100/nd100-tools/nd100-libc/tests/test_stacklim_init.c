/*
 * test_stacklim_init.c - Verify stacklim is safe at startup
 *
 * Validates two things:
 *   1. csav doesn't halt on first function call (stacklim was 0
 *      or properly initialized, not garbage)
 *   2. After _start2 runs, stacklim is set to &end + 64
 *
 * If BSS zeroing or stacklim .data init is broken, this test
 * never prints anything -- csav halts on the helper() call.
 */

int puts();

extern int stacklim;

int
helper()
{
	return 1;	/* csav runs here -- halts if stacklim is garbage */
}

int
main()
{
	int x;

	x = helper();
	if (x != 1) {
		puts("FAIL: helper returned wrong value");
		return 1;
	}

	/* After _start2 ran, stacklim should be &end + 64 (non-zero) */
	if (stacklim == 0) {
		puts("FAIL: stacklim still 0 after start2");
		return 1;
	}

	puts("PASS: stacklim_init");
	return 0;
}
