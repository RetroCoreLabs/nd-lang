/* Test: chained FP operations */
/* (2.0 + 3.0) * 4.0 - 8.0 = 12.0 */

double a, b, c, d, e;

int main()
{
	a = 2.0;
	b = 3.0;
	c = a + b;
	d = c * 4.0;
	e = d - 8.0;
	if (e < 12.0)
		return 1;
	if (e > 12.0)
		return 2;
	return 0;
}
