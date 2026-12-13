/* Test: FP arithmetic with negative values */

double a, b, c;

int main()
{
	/* -5.0 + 3.0 = -2.0 */
	a = -5.0;
	b = 3.0;
	c = a + b;
	if (c < -2.0) return 1;
	if (c > -2.0) return 2;

	/* -3.0 * -4.0 = 12.0 */
	a = -3.0;
	b = -4.0;
	c = a * b;
	if (c < 12.0) return 3;
	if (c > 12.0) return 4;

	/* -12.0 / 3.0 = -4.0 */
	c = c / -3.0;
	if (c < -4.0) return 5;
	if (c > -4.0) return 6;

	/* -100.0 - (-25.0) = -75.0 */
	a = -100.0;
	b = -25.0;
	c = a - b;
	if (c < -75.0) return 7;
	if (c > -75.0) return 8;

	return 0;
}
