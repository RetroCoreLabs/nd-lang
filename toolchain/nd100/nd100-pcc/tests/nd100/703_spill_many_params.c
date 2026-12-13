/*
 * Test 703: Many parameters (B+2..B+10) with spill active.
 * Verifies that ALL parameter slots at positive B offsets
 * are accessed via direct ,b N even when spill is active.
 *
 * The function has 8 parameters and a large local array
 * to trigger spill. Each parameter must survive.
 *
 * Checks:
 *  1 - param a wrong
 *  2 - param h wrong
 *  3 - mid-params wrong
 *  4 - sum of all params wrong
 * 21 - all pass
 */

int dummy(x)
	int x;
{
	return x;
}

int many_params(a, b, c, d, e, f, g, h)
	int a, b, c, d, e, f, g, h;
{
	int buf[120];
	int sum;

	buf[0] = a;
	buf[119] = h;

	/* call to establish argsz */
	dummy(buf[0]);

	sum = a + b + c + d + e + f + g + h;
	/* 10+20+30+40+50+60+70+80 = 360 */

	if (a != 10) return 1;
	if (h != 80) return 2;
	if (d != 40) return 3;
	if (sum != 360) return 4;

	return 21;
}

main()
{
	return many_params(10, 20, 30, 40, 50, 60, 70, 80);
}
