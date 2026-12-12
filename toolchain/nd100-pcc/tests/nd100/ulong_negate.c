/* Test: UMINUS on unsigned long (Fix #74) */

unsigned long
negate(unsigned long val)
{
	return -val;
}

int
main()
{
	unsigned long r, s;

	/* -0 should give 0 */
	r = negate(0);
	if (r != 0)
		return 1;

	/* -42: low word should be -42 as int */
	r = negate(42);
	if ((int)r != -42)
		return 2;

	/* roundtrip: negate(negate(42)) == 42 */
	r = negate(42);
	s = negate(r);
	if ((int)s != 42)
		return 3;

	/* -1 + 1 == 0 in unsigned arithmetic */
	r = negate(1);
	r = r + 1;
	if (r != 0)
		return 4;

	return 0;
}
