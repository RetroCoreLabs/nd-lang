/*
 * Test 700: spill must not redirect positive B-offsets (parameters).
 * Regression test for Bug #113.
 *
 * When maxargsz > 127, spill_near_limit goes negative, inverting
 * the spill check and redirecting parameter accesses (B+2, B+3)
 * to the uninitialized overflow BSS area. The parameter value
 * is lost, replaced by zero.
 *
 * Trigger: function with many outgoing args (large maxargsz)
 * AND enough locals to activate spill (NNN=127).
 *
 * Checks:
 *  1 - first param lost to spill
 *  2 - second param lost to spill
 *  3 - computed value wrong
 * 21 - all pass
 */

int bigcall(a, b, c, d, e, f, g, h, i, j)
	int a, b, c, d, e, f, g, h, i, j;
{
	return a + b + c + d + e + f + g + h + i + j;
}

int work(ip, val)
	int *ip;
	int val;
{
	int buf[60];
	int x, y, z;
	int r;

	buf[0] = val;
	buf[59] = val + 1;
	x = *ip;
	y = bigcall(1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
	z = buf[0] + buf[59];
	r = x + y + z + val;
	return r;
}

main()
{
	int data;
	int result;

	data = 42;
	result = work(&data, 7);

	if (data != 42) return 1;
	if (result != 42 + 55 + 15 + 7) return 2;

	return 21;
}
