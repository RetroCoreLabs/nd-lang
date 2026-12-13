/* Test: thorough FP division */

double a, b, c;

int main()
{
	/* 10.0 / 2.0 = 5.0 */
	a = 10.0;
	b = 2.0;
	c = a / b;
	if (c < 5.0) return 1;
	if (c > 5.0) return 2;

	/* 1.0 / 4.0 = 0.25 */
	a = 1.0;
	b = 4.0;
	c = a / b;
	if (c < 0.25) return 3;
	if (c > 0.25) return 4;

	/* 100.0 / 8.0 = 12.5 */
	a = 100.0;
	b = 8.0;
	c = a / b;
	if (c < 12.5) return 5;
	if (c > 12.5) return 6;

	/* -15.0 / 3.0 = -5.0 */
	a = -15.0;
	b = 3.0;
	c = a / b;
	if (c < -5.0) return 7;
	if (c > -5.0) return 8;

	/* 7.0 / -2.0 = -3.5 */
	a = 7.0;
	b = -2.0;
	c = a / b;
	if (c < -3.5) return 9;
	if (c > -3.5) return 10;

	/* -20.0 / -4.0 = 5.0 */
	a = -20.0;
	b = -4.0;
	c = a / b;
	if (c < 5.0) return 11;
	if (c > 5.0) return 12;

	/* large / large = 1.0 */
	a = 65536.0;
	b = 65536.0;
	c = a / b;
	if (c < 1.0) return 13;
	if (c > 1.0) return 14;

	/* 1.0 / 1024.0 = 0.0009765625 (exact power of 2) */
	a = 1.0;
	b = 1024.0;
	c = a / b;
	/* verify by multiplying back: c * 1024 should be 1.0 */
	c = c * 1024.0;
	if (c < 1.0) return 15;
	if (c > 1.0) return 16;

	/* 355.0 / 113.0 ~ 3.14159... (pi approximation) */
	/* verify it's between 3.0 and 4.0 */
	a = 355.0;
	b = 113.0;
	c = a / b;
	if (c < 3.0) return 17;
	if (c > 4.0) return 18;

	/* chained: (100.0 / 5.0) / 4.0 = 5.0 */
	a = 100.0;
	c = a / 5.0;
	c = c / 4.0;
	if (c < 5.0) return 19;
	if (c > 5.0) return 20;

	return 0;
}
