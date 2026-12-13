/*
 * Test 660: Near-zone variables survive heavy far-zone operations.
 *
 * Bug pattern (namei): B-9 and B-10 (near zone) corrupted while
 * far-zone array and long variables are written/read via _ovf.
 * This test places sentinel ints in the near zone (first declared,
 * so lowest B-offset) and a large array in the far zone, then
 * verifies sentinels after every far-zone operation.
 *
 * Frame layout (approx):
 *   B-1..B-5:   near-zone ints (sent1..sent5)
 *   B-6..B-7:   long lv (near zone, 2 words)
 *   B-8..B-127: far-zone array a[120] -> _ovf
 *   B-128:      stkcallpos (arg staging)
 */

int g_val;

int use_val(x) int x; { return x; }

int
test_near_far(n)
	int n;
{
	int a[120];
	long lv;
	int sent1, sent2, sent3, sent4, sent5;
	int i;

	/* Set near-zone sentinels to known values */
	sent1 = 100;
	sent2 = 200;
	sent3 = 300;
	sent4 = 400;
	sent5 = 500;

	/* Heavy far-zone writes */
	i = 0;
	while (i < 120) {
		a[i] = i + n;
		i = i + 1;
	}

	/* Check sentinels after array fill */
	if (sent1 != 100) return 1;
	if (sent2 != 200) return 2;

	/* Long variable store (STD in far zone) */
	lv = 65537;

	/* Check sentinels after long store */
	if (sent3 != 300) return 3;
	if (sent4 != 400) return 4;

	/* Far-zone reads + computation */
	g_val = a[0] + a[60] + a[119];

	/* Check sentinels after far-zone reads */
	if (sent5 != 500) return 5;
	if (sent1 != 100) return 6;

	/* Modify near-zone, verify far-zone unaffected */
	sent1 = 999;
	sent2 = 888;
	if (a[0] != n) return 7;
	if (a[119] != 119 + n) return 8;

	/* Long readback */
	if (lv != 65537) return 9;

	/* Function call (tests arg staging doesn't clobber near) */
	use_val(a[50]);
	if (sent3 != 300) return 10;
	if (sent4 != 400) return 11;
	if (sent5 != 500) return 12;

	return 0;
}

main()
{
	return test_near_far(1);
}
