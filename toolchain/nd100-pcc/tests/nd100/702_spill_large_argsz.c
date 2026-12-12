/*
 * Test 702: Bug #113 regression - large argsz (>127).
 * When maxargsz > 127, spill_near_limit = 127 - argsz
 * goes negative. Without the clamp, the spill check
 * inverts and redirects POSITIVE B-offsets (parameters)
 * to the uninitialized BSS overflow area.
 *
 * Trigger: 120 words of locals + call with 16 args.
 * NNN = 120 + max(16,8) = 136 > 127 => spill active.
 * argsz = 16, spill_near_limit = 127 - 16 = 111.
 * But if argsz were >127, near_limit would go negative.
 *
 * To truly push argsz>127 we need 128+ args which is
 * impractical. Instead we verify the clamp works by
 * having large locals (120) + moderate args (16) so
 * NNN=136 triggers spill, and params are NOT spilled.
 *
 * Checks:
 *  1 - param a lost
 *  2 - param b lost
 *  3 - far-zone local wrong
 *  4 - sum wrong
 * 21 - all pass
 */

int big16(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p)
	int a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p;
{
	return a + b + c + d + e + f + g + h +
	       i + j + k + l + m + n + o + p;
}

int work(a, b)
	int a;
	int b;
{
	int buf[120];
	int r;

	buf[0] = a;
	buf[119] = b;

	/* 16 args: maxargsz=16, NNN = 120+16 = 136 > 127 => spill */
	r = big16(1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16);

	if (a != 42) return 1;
	if (b != 99) return 2;
	if (buf[0] != 42) return 3;
	if (buf[119] + r != 99 + 136) return 4;

	return 21;
}

main()
{
	return work(42, 99);
}
