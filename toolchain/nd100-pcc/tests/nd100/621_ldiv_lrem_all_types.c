/*
 * Test 621: long div/mod with all integer divisor types
 *
 * Comprehensive regression test for Bug #109: ensures SCONV
 * for every integer type correctly places the widened divisor
 * in T:X (not A:D) before __ldiv/__lrem calls.
 *
 * Tests: signed int, unsigned int, signed char, unsigned char
 * as divisors for both / and % on long dividend.
 */

long n;
int si;
unsigned ui;

main()
{
	/* --- signed int divisor (was already correct) --- */
	n = 42;
	si = 10;
	n = n % si;
	if (n != 2)
		exit(1);

	n = 42;
	si = 10;
	n = n / si;
	if (n != 4)
		exit(2);

	/* --- unsigned int divisor (Bug #109) --- */
	n = 42;
	ui = 10;
	n = n % ui;
	if (n != 2)
		exit(3);

	n = 42;
	ui = 10;
	n = n / ui;
	if (n != 4)
		exit(4);

	/* --- unsigned char divisor --- */
	n = 100;
	n = n % (unsigned char)7;
	if (n != 2)
		exit(5);

	n = 100;
	n = n / (unsigned char)7;
	if (n != 14)
		exit(6);

	/* --- signed char divisor --- */
	n = 100;
	n = n % (char)7;
	if (n != 2)
		exit(7);

	n = 100;
	n = n / (char)7;
	if (n != 14)
		exit(8);

	/* --- long / long (no SCONV needed, sanity check) --- */
	n = 100;
	n = n % (long)7;
	if (n != 2)
		exit(9);

	n = 100;
	n = n / (long)7;
	if (n != 14)
		exit(10);

	/* --- unsigned int divisor, larger values --- */
	n = 30000;
	ui = 1000;
	n = n / ui;
	if (n != 30)
		exit(11);

	n = 30000;
	ui = 1000;
	n = n % ui;
	if (n != 0)
		exit(12);

	/* --- kernel printn pattern: n%b and n/b loop --- */
	n = 255;
	ui = 8;
	n = n % ui;
	if (n != 7)
		exit(13);

	n = 255;
	ui = 8;
	n = n / ui;
	if (n != 31)
		exit(14);

	exit(21);
}
