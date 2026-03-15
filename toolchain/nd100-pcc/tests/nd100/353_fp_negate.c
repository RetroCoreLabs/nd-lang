/* Test: floating point negation (fabs pattern) */
/* negate -3.0, result should be 3.0 */

double a, b;

int main()
{
	a = -3.0;
	b = -a;
	if (b < 3.0)
		return 1;
	if (b > 3.0)
		return 2;
	return 0;
}
