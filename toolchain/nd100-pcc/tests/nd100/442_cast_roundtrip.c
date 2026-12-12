/*
 * NEGATIVE TEST (.compile_fail): a char* -> non-char* pointer cast
 * loses the byte-offset word and is now a hard compile error on
 * ND-100 (no -Wno-error=charptr-cast escape hatch).  This test
 * PASSES when compilation FAILS.  The original runtime body is
 * kept below so the rejected pattern is visible.
 */
/* Cast roundtrip: char* -> int* -> char* loses byte offset.
 * Starting from word-aligned char* (X=0), the roundtrip
 * is safe. Starting from odd byte (X=1), the roundtrip
 * loses precision. This test verifies the safe case.
 */
int arr[4];

int test_roundtrip_aligned()
{
	char *cp1, *cp2;
	int *ip;

	arr[0] = 0x4142;
	arr[1] = 0x4344;

	cp1 = (char *)arr;
	ip = (int *)cp1;
	cp2 = (char *)ip;

	if (cp1 != cp2) return 1;
	if (cp2[0] != 0x41) return 2;
	return 0;
}

int test_funcptr_through_int()
{
	int (*fp)();
	char *cp;

	fp = (int (*)())0;
	cp = (char *)fp;
	fp = (int (*)())cp;

	if (fp != (int (*)())0) return 3;
	return 0;
}

main()
{
	int r;
	r = test_roundtrip_aligned();
	if (r) return r;
	r = test_funcptr_through_int();
	if (r) return r;
	return 0;
}
