/*
 * Test 619: long % unsigned int -- divisor register placement
 *
 * Bug #109: SCONV uint->long placed divisor in A:D instead of T:X.
 * The subsequent LDD to load the dividend into A:D clobbered the
 * divisor.  __lrem read garbage from T:X.
 *
 * Fixed by adding NRES(RegAD) to the unsigned SCONV templates so
 * the register allocator inserts rmove AD->TX when __lrem needs
 * the divisor in T:X.
 */

long n;
unsigned b;

main()
{
	n = 42;
	b = 10;

	n = n % b;
	if (n != 2)
		exit(1);

	/* 100 % 7 = 2 */
	n = 100;
	b = 7;
	n = n % b;
	if (n != 2)
		exit(2);

	/* large dividend */
	n = 10000;
	b = 300;
	n = n % b;
	if (n != 100)
		exit(3);

	exit(21);
}
