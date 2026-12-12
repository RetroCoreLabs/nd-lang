/* sizeof audit: array types
 * Arrays: sizeof = element_count * sizeof(element)
 */
int
main()
{
	char c10[10];
	int i10[10];
	long l7[7];
	short s5[5];
	int i1[1];
	char c1[1];
	long l1[1];

	/* char arrays: N chars * 1 byte = N bytes */
	if (sizeof(c10) != 10) return 1;
	if (sizeof(c1) != 1) return 2;

	/* int arrays: N ints * 2 bytes = 2N bytes */
	if (sizeof(i10) != 20) return 3;
	if (sizeof(i1) != 2) return 4;

	/* long arrays: N longs * 4 bytes = 4N bytes */
	if (sizeof(l7) != 28) return 5;   /* the daddr_t[7] case! */
	if (sizeof(l1) != 4) return 6;

	/* short arrays: N shorts * 2 bytes = 2N bytes */
	if (sizeof(s5) != 10) return 7;

	return 0;
}
