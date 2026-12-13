/* Char array edge cases: odd/even lengths, boundary access,
 * write then read back, adjacent arrays.
 */

char g1[1];
char g2[2];
char g3[3];
char g4[4];
char g5[5];
char g7[7];

/* Test odd/even array write+read via charptr */
int test_array_sizes()
{
	char *p;

	/* char[1] = 1 byte = 1 word (padded) */
	p = g1;
	p[0] = 42;
	if (p[0] != 42) return 1;

	/* char[2] = 2 bytes = 1 word */
	p = g2;
	p[0] = 10;
	p[1] = 20;
	if (p[0] != 10) return 2;
	if (p[1] != 20) return 3;

	/* char[3] = 3 bytes = 2 words */
	p = g3;
	p[0] = 30;
	p[1] = 31;
	p[2] = 32;
	if (p[0] != 30) return 4;
	if (p[1] != 31) return 5;
	if (p[2] != 32) return 6;

	/* char[4] = 4 bytes = 2 words */
	p = g4;
	p[0] = 40;
	p[1] = 41;
	p[2] = 42;
	p[3] = 43;
	if (p[0] != 40) return 7;
	if (p[3] != 43) return 8;

	/* char[5] = 5 bytes = 3 words */
	p = g5;
	p[0] = 50;
	p[1] = 51;
	p[2] = 52;
	p[3] = 53;
	p[4] = 54;
	if (p[0] != 50) return 9;
	if (p[4] != 54) return 10;

	/* char[7] = 7 bytes = 4 words */
	p = g7;
	p[0] = 70;
	p[6] = 76;
	if (p[0] != 70) return 11;
	if (p[6] != 76) return 12;

	return 0;
}

/* Test that adjacent global arrays dont overlap */
char aa[4];
char bb[4];

int test_no_overlap()
{
	char *pa, *pb;
	pa = aa;
	pb = bb;

	pa[0] = 1; pa[1] = 2; pa[2] = 3; pa[3] = 4;
	pb[0] = 10; pb[1] = 20; pb[2] = 30; pb[3] = 40;

	/* writing bb should not clobber aa */
	if (pa[0] != 1) return 20;
	if (pa[3] != 4) return 21;
	if (pb[0] != 10) return 22;
	if (pb[3] != 40) return 23;

	return 0;
}

main()
{
	int r;
	r = test_array_sizes();
	if (r) return r;
	r = test_no_overlap();
	if (r) return r;
	return 0;
}
