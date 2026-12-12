/*
 * unsigned int / and % with a divisor of 0100000 or more, divisor 1
 * with a dividend of 0100000 or more, and constant divisors.
 *
 * RDIV divides the signed A:D by the signed divisor: 256 / 65534 gave
 * -128 and 65535 / 1 overflowed.  Zo (arch/nd100/local2.c) now handles
 * those cases; constant divisors pick the case at compile time.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

unsigned a, b, q, r;

t(x, y, eq, er)
unsigned x, y, eq, er;
{
	a = x;
	b = y;
	q = a / b;
	r = a % b;
	return (q == eq && r == er);
}

main()
{
	if (!t((unsigned)256, (unsigned)65534, (unsigned)0, (unsigned)256))
		return 1;
	if (!t((unsigned)65535, (unsigned)65534, (unsigned)1, (unsigned)1))
		return 2;
	if (!t((unsigned)65535, (unsigned)1, (unsigned)65535, (unsigned)0))
		return 3;
	if (!t((unsigned)40000, (unsigned)3, (unsigned)13333, (unsigned)1))
		return 4;
	if (!t((unsigned)32768, (unsigned)32768, (unsigned)1, (unsigned)0))
		return 5;
	if (!t((unsigned)0, (unsigned)40000, (unsigned)0, (unsigned)0))
		return 6;
	a = 65535;
	if (a / 1 != 65535 || a % 1 != 0)
		return 7;
	if (a / 2 != 32767 || a % 2 != 1)
		return 8;
	a = 50000;
	if (a / 32767 != 1 || a % 32767 != 17233)
		return 9;
	if (a / ((unsigned)40000) != 1 || a % ((unsigned)40000) != 10000)
		return 10;
	return 0;
}
