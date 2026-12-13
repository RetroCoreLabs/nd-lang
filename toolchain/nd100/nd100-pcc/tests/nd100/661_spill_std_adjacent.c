/*
 * Test 661: STD (double-word store) doesn't corrupt adjacent variables.
 *
 * STD stores A to [B+N] and D to [B+N+1]. If a long variable is
 * adjacent to an int, the STD must not overwrite the int.
 * This test places ints between longs and verifies integrity.
 *
 * Tests both near-zone and far-zone STD stores.
 */

int
test_std_adjacent(n)
	int n;
{
	int pad[115];
	int guard1;
	long lv1;
	int guard2;
	long lv2;
	int guard3;
	int i;

	/* Initialize guards */
	guard1 = 0x1111;
	guard2 = 0x2222;
	guard3 = 0x3333;

	/* Fill pad array (far zone) */
	i = 0;
	while (i < 115) {
		pad[i] = i;
		i = i + 1;
	}

	/* Store longs (STD instructions) */
	lv1 = 131073;  /* 0x20001: MSW=2, LSW=1 */
	lv2 = 196610;  /* 0x30002: MSW=3, LSW=2 */

	/* Verify guards not clobbered by STD */
	if (guard1 != 0x1111) return 1;
	if (guard2 != 0x2222) return 2;
	if (guard3 != 0x3333) return 3;

	/* Verify long values correct */
	if (lv1 != 131073) return 4;
	if (lv2 != 196610) return 5;

	/* Modify longs again, recheck guards */
	lv1 = 65538;   /* 0x10002 */
	lv2 = 262147;  /* 0x40003 */

	if (guard1 != 0x1111) return 6;
	if (guard2 != 0x2222) return 7;
	if (guard3 != 0x3333) return 8;

	/* Verify pad array survived */
	if (pad[0] != 0) return 9;
	if (pad[114] != 114) return 10;

	return 0;
}

main()
{
	return test_std_adjacent(1);
}
