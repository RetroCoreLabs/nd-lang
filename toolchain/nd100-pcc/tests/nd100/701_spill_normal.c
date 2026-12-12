/*
 * Test 701: Normal spill - baseline test.
 * NNN > 127 from large local array, small argsz.
 *
 * Verifies that locals in the far zone are correctly
 * redirected to the BSS overflow area and that
 * near-zone locals still use direct B-relative access.
 *
 * Checks:
 *  1 - first far-zone local wrong
 *  2 - last far-zone local wrong
 *  3 - near-zone local wrong
 *  4 - sum of spilled locals wrong
 * 21 - all pass
 */

int sink;

int helper(a)
	int a;
{
	return a + 1;
}

int spill_normal()
{
	int buf[120];
	int near1, near2;
	int i, sum;

	/* near-zone locals */
	near1 = 100;
	near2 = 200;

	/* fill far-zone array */
	buf[0] = 10;
	buf[1] = 20;
	buf[30] = 300;
	buf[119] = 610;

	/* force argsz via a function call */
	sink = helper(buf[0]);

	sum = buf[0] + buf[1] + buf[30] + buf[119];
	/* sum = 10 + 20 + 300 + 610 = 940 */

	if (buf[0] != 10) return 1;
	if (buf[119] != 610) return 2;
	if (near1 != 100) return 3;
	if (sum != 940) return 4;

	return 21;
}

main()
{
	return spill_normal();
}
