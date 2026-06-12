/*
 * NEGATIVE TEST (.compile_fail): a char* -> non-char* pointer cast
 * loses the byte-offset word and is now a hard compile error on
 * ND-100 (no -Wno-error=charptr-cast escape hatch).  This test
 * PASSES when compilation FAILS.  The original runtime body is
 * kept below so the rejected pattern is visible.
 */
/* Casting between char* (2 words) and int* (1 word).
 * int* to char* is safe (adds X=0). char* to int* is lossy.
 * Tests the safe direction.
 */
int arr[4];

main()
{
	char *cp;
	int *ip;

	ip = arr;
	ip[0] = 100;
	ip[1] = 200;
	ip[2] = 300;

	cp = (char *)ip;
	ip = (int *)cp;

	if (ip[0] != 100) return 1;
	if (ip[1] != 200) return 2;
	if (ip[2] != 300) return 3;
	return 0;
}
