/*
 * Test 622: kernel printn() digit extraction pattern
 *
 * Reproduces the exact pattern from BSD subr_prf.c printn():
 *   do { digit = n % b; n = n / b; } while (n);
 * where n is long and b is unsigned int.
 *
 * This is the pattern that hung the kernel (Bug #109).
 */

int digits[20];

main()
{
	long n;
	unsigned b;
	int i;
	int count;

	/* Extract octal digits of 255 (should be 3,7,7) */
	n = 255;
	b = 8;
	count = 0;
	i = 0;
	do {
		digits[i] = n % b;
		n = n / b;
		i = i + 1;
		count = count + 1;
	} while (n != 0);

	/* Should have 3 digits */
	if (count != 3)
		exit(1);
	/* digits[0]=7, digits[1]=7, digits[2]=3 (reversed) */
	if (digits[0] != 7)
		exit(2);
	if (digits[1] != 7)
		exit(3);
	if (digits[2] != 3)
		exit(4);

	/* Extract decimal digits of 12345 (should be 5,4,3,2,1) */
	n = 12345;
	b = 10;
	count = 0;
	i = 0;
	do {
		digits[i] = n % b;
		n = n / b;
		i = i + 1;
		count = count + 1;
	} while (n != 0);

	if (count != 5)
		exit(5);
	if (digits[0] != 5)
		exit(6);
	if (digits[1] != 4)
		exit(7);
	if (digits[2] != 3)
		exit(8);
	if (digits[3] != 2)
		exit(9);
	if (digits[4] != 1)
		exit(10);

	/* Hex digits of 0xAB (171 decimal) = B,A (11,10) */
	n = 171;
	b = 16;
	count = 0;
	i = 0;
	do {
		digits[i] = n % b;
		n = n / b;
		i = i + 1;
		count = count + 1;
	} while (n != 0);

	if (count != 2)
		exit(11);
	if (digits[0] != 11)
		exit(12);
	if (digits[1] != 10)
		exit(13);

	exit(21);
}
