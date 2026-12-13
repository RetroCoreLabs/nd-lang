/* Test: FP division with small values and repeated halving */

double a, c;

int main()
{
	/* Repeated halving: 256.0 / 2 / 2 / ... / 2 (8 times) = 1.0 */
	a = 256.0;
	a = a / 2.0;
	a = a / 2.0;
	a = a / 2.0;
	a = a / 2.0;
	a = a / 2.0;
	a = a / 2.0;
	a = a / 2.0;
	a = a / 2.0;
	if (a < 1.0) return 1;
	if (a > 1.0) return 2;

	/* 1.0 / 16.0 = 0.0625 */
	a = 1.0;
	c = a / 16.0;
	if (c < 0.0625) return 3;
	if (c > 0.0625) return 4;

	/* 0.0625 * 16.0 = 1.0 (roundtrip) */
	c = c * 16.0;
	if (c < 1.0) return 5;
	if (c > 1.0) return 6;

	/* 3.0 / 16.0 = 0.1875 (exact in binary) */
	a = 3.0;
	c = a / 16.0;
	if (c < 0.1875) return 7;
	if (c > 0.1875) return 8;

	/* 0.5 / 0.25 = 2.0 (fraction / fraction) */
	a = 0.5;
	c = a / 0.25;
	if (c < 2.0) return 9;
	if (c > 2.0) return 10;

	return 0;
}
