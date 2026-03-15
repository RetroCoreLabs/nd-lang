/* Test: FP with fractional values */
/* Use values that are exact in binary to avoid rounding issues */

double a, b, c;

int main()
{
	/* 0.5 + 0.25 = 0.75 */
	a = 0.5;
	b = 0.25;
	c = a + b;
	if (c < 0.75) return 1;
	if (c > 0.75) return 2;

	/* 0.75 * 4.0 = 3.0 */
	c = c * 4.0;
	if (c < 3.0) return 3;
	if (c > 3.0) return 4;

	/* 0.125 * 8.0 = 1.0 */
	a = 0.125;
	c = a * 8.0;
	if (c < 1.0) return 5;
	if (c > 1.0) return 6;

	/* 1.0 / 32.0 = 0.03125 */
	a = 1.0;
	c = a / 32.0;
	if (c < 0.03125) return 7;
	if (c > 0.03125) return 8;

	/* 0.03125 * 32.0 = 1.0 (roundtrip) */
	c = c * 32.0;
	if (c < 1.0) return 9;
	if (c > 1.0) return 10;

	return 0;
}
