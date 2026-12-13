/*
 * Test 683: Store through pointer inside if-branch
 *
 * Bug: *ptr = expr inside an if-branch computes the value
 * but never generates the store-through-pointer instruction.
 * The else-branch works fine.
 *
 * Reproduces the SMD disk driver bug where *phi = click >> 6
 * generated lda ,x 0 (read) instead of sta ,x 0 (write).
 */

int flag;
int base;

static
compute(bp, plo, phi)
	int *bp;
	unsigned *plo;
	unsigned *phi;
{
	unsigned vaddr, click;

	vaddr = bp[9];
	if (flag) {
		click = base + (vaddr >> 10);
		*plo = (click & 077) << 10 | (vaddr & 01777);
		*phi = click >> 6;
	} else {
		*plo = vaddr;
		*phi = bp[14];
	}
}

main()
{
	int bp[20];
	unsigned lo, hi;

	flag = 1;
	base = 99;
	bp[9] = 47104;
	lo = 0;
	hi = 0;
	compute(bp, &lo, &hi);
	/* click = 99 + (47104 >> 10) = 99 + 46 = 145 */
	/* hi = 145 >> 6 = 2 */
	/* lo = (145 & 63) << 10 | (47104 & 1023) = 17 << 10 | 0 = 17408 */
	if (hi != 2)
		return 1;
	if (lo != 17408)
		return 2;

	/* Test else branch too */
	flag = 0;
	lo = 0;
	hi = 0;
	compute(bp, &lo, &hi);
	if (lo != 47104)
		return 3;
	if (hi != bp[14])
		return 4;

	return 0;
}
