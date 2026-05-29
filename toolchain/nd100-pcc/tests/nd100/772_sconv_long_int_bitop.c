/* SCONV long->int regression: bitwise operation patterns.
 * Tests the TX pair path: RORA/RAND/RXOR produce results in TX,
 * triggering the NLEFT(RegTX)/NRES(RegX) template.
 * This is the pattern that caused bug #113 (compress()).
 */
int main() {
	long la;
	int ib;
	int r;

	/* test1: long OR int (RORA -> TX pair) */
	la = 1L;
	ib = 0;
	r = (int)(la | (ib << 13));
	if (r != 1) return 1;

	/* test2: long OR with nonzero shift */
	la = 1024L;
	ib = 1;
	r = (int)(la | (ib << 13));
	if (r != 9216) return 2;

	/* test3: long AND int */
	la = 65535L;
	ib = 255;
	r = (int)(la & (long)ib);
	if (r != 255) return 3;

	/* test4: long XOR int */
	la = 170L;
	ib = 255;
	r = (int)(la ^ (long)ib);
	if (r != 85) return 4;

	/* test5: chained: OR then truncate */
	la = 0L;
	ib = 3;
	r = (int)(la | (long)(ib << 8));
	if (r != 768) return 5;

	/* test6: OR with zero long */
	la = 0L;
	ib = 42;
	r = (int)(la | (long)ib);
	if (r != 42) return 6;

	return 21;
}
