/*
 * Test 652: Varying maxargsz affects spill_near_limit.
 *
 * spill_near_limit = 127 - max(maxargsz, 8).
 * With 10-arg call: spill_near_limit = 127 - 10 = 117.
 * With 8-arg call: spill_near_limit = 127 - 8 = 119.
 * Variables at offsets 117-119 may flip between near/far zone
 * depending on the largest call in the function.
 *
 * This test uses a 10-arg call to shrink the near zone,
 * placing variables right at the boundary.
 */

int
big10(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10)
	int a1; int a2; int a3; int a4; int a5;
	int a6; int a7; int a8; int a9; int a10;
{
	return a1 + a10;
}

int
test_maxargs(n)
	int n;
{
	int pad[112];
	int boundary1;
	int boundary2;
	int boundary3;
	int deep1, deep2;
	int i, result;

	/* These vars are near the 117-word boundary */
	boundary1 = 0x1234;
	boundary2 = 0x5678;
	boundary3 = 0x9ABC;
	deep1 = 0xDEAD;
	deep2 = 0xBEEF;

	/* Fill pad (pushes boundary vars toward limit) */
	i = 0;
	while (i < 112) {
		pad[i] = i + n;
		i = i + 1;
	}

	/* 10-arg call shrinks near zone to 117 */
	result = big10(pad[0], pad[10], pad[20], pad[30], pad[40],
	               pad[50], pad[60], pad[70], pad[80], pad[90]);

	/* Verify boundary variables survived */
	if (boundary1 != 0x1234) return 1;
	if (boundary2 != 0x5678) return 2;
	if (boundary3 != 0x9ABC) return 3;
	if (deep1 != 0xDEAD) return 4;
	if (deep2 != 0xBEEF) return 5;

	/* Verify call result: pad[0]+pad[90] = (0+1)+(90+1) = 92 */
	if (result != 92) return 6;

	/* Modify boundary vars, re-call, verify */
	boundary1 = 0x4321;
	result = big10(boundary1, 2, 3, 4, 5, 6, 7, 8, 9, boundary2);

	/* 0x4321 + 0x5678 = 0x9999 = 39321 */
	if (result != 0x4321 + 0x5678) return 7;

	/* Deep vars unchanged */
	if (deep1 != 0xDEAD) return 8;
	if (deep2 != 0xBEEF) return 9;

	return 0;
}

main()
{
	return test_maxargs(1);
}
