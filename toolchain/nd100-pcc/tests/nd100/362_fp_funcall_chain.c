/* Test: FP through multiple function calls */
/* Tests argument passing and return values */

double add(a, b)
double a, b;
{
	return a + b;
}

double mul(a, b)
double a, b;
{
	return a * b;
}

double square(x)
double x;
{
	return mul(x, x);
}

double a, b, c;

int main()
{
	/* square(3.0) = 9.0 */
	a = square(3.0);
	if (a < 9.0) return 1;
	if (a > 9.0) return 2;

	/* add(square(4.0), square(3.0)) = 16 + 9 = 25 */
	b = add(square(4.0), square(3.0));
	if (b < 25.0) return 3;
	if (b > 25.0) return 4;

	/* mul(0.5, add(10.0, 6.0)) = 0.5 * 16 = 8 */
	c = mul(0.5, add(10.0, 6.0));
	if (c < 8.0) return 5;
	if (c > 8.0) return 6;

	return 0;
}
