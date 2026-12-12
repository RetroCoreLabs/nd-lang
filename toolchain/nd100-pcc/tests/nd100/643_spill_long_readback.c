/*
 * Test 643: Multiple longs in spill zone -- verify all read back correctly.
 *
 * Tests that longs at various positions in the spill zone are
 * stored and loaded consistently (no split between _ovf and stack).
 * Uses SCONV long->int (which uses UL via upput) to verify the LSW.
 */

int printf();

int
test_multi_long(n)
	int n;
{
	int pad[115];
	long la, lb, lc, ld;
	int i;

	i = 0;
	while (i < 115) {
		pad[i] = n + i;
		i = i + 1;
	}

	la = 65537;   /* MSW=1, LSW=1 */
	lb = 131073;  /* MSW=1, LSW=65537&0xFFFF=1 ... wait */

	/* 65537 = 0x10001: MSW=1, LSW=1 */
	la = 65537;

	/* 131074 = 0x20002: MSW=2, LSW=2 */
	lb = 131074;

	/* 196611 = 0x30003: MSW=3, LSW=3 */
	lc = 196611;

	/* 262148 = 0x40004: MSW=4, LSW=4 */
	ld = 262148;

	/* Verify LSW via (int) cast -- uses SCONV long->int with UL */
	if ((int)la != 1)
		return 1;
	if ((int)lb != 2)
		return 2;
	if ((int)lc != 3)
		return 3;
	if ((int)ld != 4)
		return 4;

	/* Verify MSW via >> 16 */
	if ((int)(la >> 16) != 1)
		return 5;
	if ((int)(lb >> 16) != 2)
		return 6;
	if ((int)(lc >> 16) != 3)
		return 7;
	if ((int)(ld >> 16) != 4)
		return 8;

	/* Verify pad */
	if (pad[0] != n)
		return 9;
	if (pad[114] != n + 114)
		return 10;

	return 0;
}

main()
{
	return test_multi_long(1000);
}
