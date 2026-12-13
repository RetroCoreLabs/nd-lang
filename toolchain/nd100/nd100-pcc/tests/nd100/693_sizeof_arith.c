/* sizeof audit: sizeof used in pointer arithmetic
 * Verify sizeof(type) as a multiplier produces correct offsets.
 * Tests the kernel pattern: bzero(addr, sizeof(arr))
 */
int
main()
{
	long arr[7];
	int iarr[5];
	int n;

	/* sizeof(long[7]) = 28, divided by sizeof(long)=4 gives 7 elements */
	n = sizeof(arr) / sizeof(arr[0]);
	if (n != 7) return 1;

	/* sizeof(int[5]) = 10, divided by sizeof(int)=2 gives 5 elements */
	n = sizeof(iarr) / sizeof(iarr[0]);
	if (n != 5) return 2;

	/* sizeof as loop bound - iterate all words of long array */
	/* 28 bytes / 2 bytes per word = 14 words = correct for 7 longs */
	n = sizeof(arr) / sizeof(int);
	if (n != 14) return 3;

	return 0;
}
