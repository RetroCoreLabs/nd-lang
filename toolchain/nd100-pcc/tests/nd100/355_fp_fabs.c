/* Test: fabs pattern from bug report #012 */

double
fabs(value)
double value;
{
	if (value < 0.0)
		value = -value;
	return value;
}

double a, b;

int main()
{
	a = -7.0;
	b = fabs(a);
	if (b < 7.0)
		return 1;
	if (b > 7.0)
		return 2;
	a = 4.0;
	b = fabs(a);
	if (b < 4.0)
		return 3;
	if (b > 4.0)
		return 4;
	return 0;
}
