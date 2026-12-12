/* Test: floating point multiplication */
/* 3.0 * 4.0 = 12.0 (exact in binary) */

double a, b, c;

int main()
{
	a = 3.0;
	b = 4.0;
	c = a * b;
	if (c < 12.0)
		return 1;
	if (c > 12.0)
		return 2;
	return 0;
}
