/*
 * test_bss_zero.c - Verify BSS is zeroed at program start
 *
 * K&R C guarantees uninitialized globals start at 0.
 * crt0.s must zero BSS (_edata.._end) before calling _start2.
 * Without this, _stacklim in csav contains garbage and halts.
 */

int puts();

int bss_var1;		/* BSS: must be 0 */
int bss_var2;		/* BSS: must be 0 */
int bss_array[4];	/* BSS: must be all 0 */
int data_var = 42;	/* DATA: control, must be 42 */

int
main()
{
	int fail;
	int i;

	fail = 0;

	if (bss_var1 != 0) { puts("FAIL: bss_var1 != 0"); fail = 1; }
	if (bss_var2 != 0) { puts("FAIL: bss_var2 != 0"); fail = 1; }
	for (i = 0; i < 4; i++) {
		if (bss_array[i] != 0) {
			puts("FAIL: bss_array element != 0");
			fail = 1;
		}
	}

	/* Control: DATA segment preserved */
	if (data_var != 42) { puts("FAIL: data_var != 42"); fail = 1; }

	if (fail == 0)
		puts("PASS: bss_zero");
	return fail;
}
