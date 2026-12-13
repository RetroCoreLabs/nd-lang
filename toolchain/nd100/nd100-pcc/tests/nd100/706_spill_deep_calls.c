/*
 * Test 706: Deep call chains driving maxargsz up.
 * Multiple calls with different arg counts in the same
 * function. The largest call determines maxargsz.
 * Spill must work correctly regardless of which call
 * is the largest.
 *
 * Checks:
 *  1 - 2-arg call result wrong
 *  2 - 8-arg call result wrong
 *  3 - local array corrupted after calls
 *  4 - final sum wrong
 * 21 - all pass
 */

int add2(a, b)
	int a, b;
{
	return a + b;
}

int add8(a, b, c, d, e, f, g, h)
	int a, b, c, d, e, f, g, h;
{
	return a + b + c + d + e + f + g + h;
}

int deep_calls()
{
	int buf[120];
	int r1, r2;

	buf[0] = 11;
	buf[50] = 22;
	buf[119] = 33;

	r1 = add2(buf[0], buf[50]);
	/* r1 = 11 + 22 = 33 */

	r2 = add8(1, 2, 3, 4, 5, 6, 7, 8);
	/* r2 = 36 */

	if (r1 != 33) return 1;
	if (r2 != 36) return 2;
	if (buf[119] != 33) return 3;
	if (r1 + r2 + buf[0] != 33 + 36 + 11) return 4;

	return 21;
}

main()
{
	return deep_calls();
}
