/*
 * Test 664: Long variables in both near and far zones.
 *
 * Places long variables at different stack depths so some
 * land in near zone (direct B-relative STD/LDD) and some
 * in far zone (_ovf redirect). Verifies each is independent.
 * Tests STD/LDD boundary split (upput MSW/LSW routing).
 */

int
test_long_zones(n)
	int n;
{
	int pad[116];
	long far_long1;
	long far_long2;
	int mid_guard;
	long near_long;
	int near_guard;
	int i;

	/* Set guards */
	near_guard = 0x5555;
	mid_guard = 0x7777;

	/* Store longs */
	near_long = 65537;     /* 0x10001 */
	far_long1 = 131074;    /* 0x20002 */
	far_long2 = 196611;    /* 0x30003 */

	/* Fill array (far zone) */
	i = 0;
	while (i < 116) {
		pad[i] = i + n;
		i = i + 1;
	}

	/* Verify all longs independently */
	if (near_long != 65537) return 1;
	if (far_long1 != 131074) return 2;
	if (far_long2 != 196611) return 3;

	/* Verify guards */
	if (near_guard != 0x5555) return 4;
	if (mid_guard != 0x7777) return 5;

	/* Modify far longs, verify near unaffected */
	far_long1 = 262148;   /* 0x40004 */
	far_long2 = 327685;   /* 0x50005 */

	if (near_long != 65537) return 6;
	if (near_guard != 0x5555) return 7;

	/* Modify near long, verify far unaffected */
	near_long = 393222;   /* 0x60006 */

	if (far_long1 != 262148) return 8;
	if (far_long2 != 327685) return 9;

	/* Verify array */
	if (pad[0] != n) return 10;
	if (pad[115] != 115 + n) return 11;

	return 0;
}

main()
{
	return test_long_zones(1);
}
