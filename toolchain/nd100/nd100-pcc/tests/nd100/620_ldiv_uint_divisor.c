/*
 * Test 620: long / unsigned int -- divisor register placement
 *
 * Same root cause as Bug #109 (test 619) but for division.
 * SCONV uint->long placed divisor in A:D, LDD clobbered it.
 */

long n;
unsigned b;

main()
{
	n = 42;
	b = 10;

	n = n / b;
	if (n != 4)
		exit(1);

	/* 100 / 7 = 14 */
	n = 100;
	b = 7;
	n = n / b;
	if (n != 14)
		exit(2);

	/* large dividend */
	n = 10000;
	b = 300;
	n = n / b;
	if (n != 33)
		exit(3);

	exit(21);
}
