/* Test: FP reciprocal and division identity checks */

double a, b, c, r;

double recip(x)
double x;
{
	return 1.0 / x;
}

int main()
{
	/* 1/2 = 0.5 */
	r = recip(2.0);
	if (r < 0.5) return 1;
	if (r > 0.5) return 2;

	/* 1/4 = 0.25 */
	r = recip(4.0);
	if (r < 0.25) return 3;
	if (r > 0.25) return 4;

	/* 1/8 = 0.125 */
	r = recip(8.0);
	if (r < 0.125) return 5;
	if (r > 0.125) return 6;

	/* 1/0.5 = 2.0 */
	r = recip(0.5);
	if (r < 2.0) return 7;
	if (r > 2.0) return 8;

	/* a / a = 1.0 for various values */
	a = 42.0;
	c = a / a;
	if (c < 1.0) return 9;
	if (c > 1.0) return 10;

	a = 12345.0;
	c = a / a;
	if (c < 1.0) return 11;
	if (c > 1.0) return 12;

	a = 0.03125;
	c = a / a;
	if (c < 1.0) return 13;
	if (c > 1.0) return 14;

	/* (a * b) / b = a */
	a = 7.0;
	b = 13.0;
	c = a * b;
	c = c / b;
	if (c < 7.0) return 15;
	if (c > 7.0) return 16;

	return 0;
}
