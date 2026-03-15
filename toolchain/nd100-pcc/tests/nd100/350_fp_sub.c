/* Test: floating point subtraction */
/* 8.0 - 3.0 = 5.0 (exact in binary) */

double a, b, c;

int main()
{
	a = 8.0;
	b = 3.0;
	c = a - b;
	if (c < 5.0)
		return 1;
	if (c > 5.0)
		return 2;
	return 0;
}
