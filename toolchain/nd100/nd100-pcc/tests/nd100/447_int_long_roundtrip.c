/* Bug 028: (int)(long)x returns 0 instead of x.
 * Int-to-long promotion and long-to-int truncation are inconsistent.
 */

main()
{
	int a, b;
	long x;

	a = 100;
	x = a;
	b = (int)x;
	if (b != 100) return 1;

	a = -1;
	x = a;
	b = (int)x;
	if (b != -1) return 2;

	a = 32767;
	x = a;
	b = (int)x;
	if (b != 32767) return 3;

	return 0;
}
