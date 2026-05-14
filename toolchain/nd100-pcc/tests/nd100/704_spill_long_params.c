/*
 * Test 704: Long (2-word) parameters with spill active.
 * Long params occupy B+N and B+N+1. With spill active,
 * both words must come from the correct location (stack,
 * not BSS). Tests upput() correctness for long OREG.
 *
 * Checks:
 *  1 - long param a MSW wrong
 *  2 - long param a value wrong
 *  3 - long param b value wrong
 *  4 - sum of longs wrong
 * 21 - all pass
 */

int dummy(x)
	int x;
{
	return x;
}

int test_long_params(a, b)
	long a;
	long b;
{
	int buf[120];
	long sum;

	buf[0] = 1;
	buf[119] = 2;

	dummy(buf[0]);

	sum = a + b;
	/* a=100000, b=200000, sum=300000 */

	if (a != 100000) return 1;
	if (b != 200000) return 2;
	if (sum != 300000) return 3;

	return 21;
}

main()
{
	return test_long_params(100000, 200000);
}
