/*
 * Test 641: Long variable straddling the near/far spill boundary.
 *
 * Bug: upput() adds +1 to OREG offset for the LSW of a long.
 * If the MSW is at the first far offset, the LSW falls exactly
 * at the boundary and doesn't trigger the spill redirect.
 * The MSW goes to _ovf, the LSW goes to the stack.
 *
 * Fix: upput checks if the ORIGINAL offset is in the spill zone
 * and emits _ovf+adj+1 directly, bypassing adrput.
 */

int printf();
int dummy();

int
test_long_boundary(n)
	int n;
{
	int pad[118];
	long boundary_long;
	int i;
	int msw, lsw;

	i = 0;
	while (i < 118) {
		pad[i] = n + i;
		i = i + 1;
	}

	/* Store a known long: 65537 = 0x10001 */
	/* MSW = 1, LSW = 1 -- both small, avoids int>INT_MAX */
	boundary_long = 65537;

	/* Extract MSW and LSW as ints */
	msw = (int)(boundary_long >> 16);
	lsw = (int)boundary_long;
	/* lsw uses SCONV long->int which loads UL (upput +1) */

	if (msw != 1)
		return 1;
	/* LSW of 65537 = 1 */
	if (lsw != 1)
		return 2;

	/* Store another value and verify */
	boundary_long = 131074;  /* 0x20002: MSW=2, LSW=2 */
	msw = (int)(boundary_long >> 16);
	lsw = (int)boundary_long;
	if (msw != 2)
		return 3;
	if (lsw != 2)
		return 4;

	/* Verify pad survived */
	if (pad[0] != n)
		return 5;
	if (pad[117] != n + 117)
		return 6;

	dummy(pad[59]);

	return 0;
}

int dummy(x) int x; { return x; }

main()
{
	return test_long_boundary(500);
}
