/*
 * Test 663: Call staging area doesn't clobber near-zone locals.
 *
 * With spill active, stkcallpos = B-128 (NNN clamped to 127).
 * Large calls (10+ args) stage arguments at B-128 downward.
 * STD for long args writes to B-127/B-126 (call staging gap).
 * Verify near-zone locals survive.
 */

int
big_call(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10)
	int a1; int a2; int a3; int a4; int a5;
	int a6; int a7; int a8; int a9; int a10;
{
	return a1 + a5 + a10;
}

int
test_call_staging(n)
	int n;
{
	int pad[115];
	int near1, near2, near3;
	int result;
	int i;

	near1 = 11;
	near2 = 22;
	near3 = 33;

	/* Fill far-zone array */
	i = 0;
	while (i < 115) {
		pad[i] = i + n;
		i = i + 1;
	}

	/* Near-zone check before call */
	if (near1 != 11) return 1;
	if (near2 != 22) return 2;
	if (near3 != 33) return 3;

	/* 10-arg call: large arg staging area */
	result = big_call(pad[0], pad[10], pad[20], pad[30], pad[40],
	                  pad[50], pad[60], pad[70], pad[80], pad[90]);

	/* Near-zone check after large call */
	if (near1 != 11) return 4;
	if (near2 != 22) return 5;
	if (near3 != 33) return 6;

	/* Second large call */
	result = big_call(1, 2, 3, 4, 5, 6, 7, 8, 9, 10);

	/* a1+a5+a10 = 1+5+10 = 16 */
	if (result != 16) return 7;

	/* Near-zone still intact */
	if (near1 != 11) return 8;
	if (near2 != 22) return 9;

	return 0;
}

main()
{
	return test_call_staging(1);
}
