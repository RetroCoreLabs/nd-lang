/* Test: floating point division */
/* 12.0 / 4.0 = 3.0 (exact in binary) */

double a, b, c;

int main()
{
	a = 12.0;
	b = 4.0;
	c = a / b;
	if (c < 3.0)
		return 1;
	if (c > 3.0)
		return 2;
	return 0;
}
