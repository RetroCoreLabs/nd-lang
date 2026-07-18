/*
 * Char pointer comparison under register pressure (several live char
 * pointers compared in one expression -> the register/register twolcomp
 * path with no fixed pair assignment must still give the two operands
 * distinct CLASSB pairs), a comparison against a function return value,
 * and comparisons against NULL (dedicated SZERO templates).
 * Returns 0 on success, else the first failing check number.
 */

char buf[64];
char *gnull;

char *
mid()
{
	return buf + 4;
}

main()
{
	char *a;
	char *b;
	char *c;
	char *d;
	int r;

	/* Four live char pointers, chained relational tests. */
	a = buf + 1;
	b = buf + 3;
	c = buf + 5;
	d = buf + 7;
	if (!(a < b && b < c && c < d)) return 1;
	if (a < b && b > c)             return 2;
	if (!((a < b) == (c < d)))      return 3;

	/* Two independent comparisons combined (pressure on both pairs). */
	r = (a < d) + (b < c) + (c < d) + (d > a);
	if (r != 4) return 4;

	/* Compare against a function return value. */
	a = buf + 2;
	if (!(a < mid())) return 5;
	if (mid() < a)    return 6;
	a = buf + 9;
	if (!(a > mid())) return 7;
	if (mid() >= a)   return 8;

	/* NULL comparisons (SZERO path, not chpcomp). */
	a = buf;
	if (a == 0)      return 9;
	if (!(a != 0))   return 10;
	gnull = 0;
	if (gnull != 0)  return 11;
	if (!(gnull == 0)) return 12;

	/* Global-null vs live pointer. */
	if (gnull == a)  return 13;
	if (!(a != gnull)) return 14;

	return 0;
}
