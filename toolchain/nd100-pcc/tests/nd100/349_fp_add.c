/* Test: floating point addition */
/* 3.0 + 2.0 = 5.0 (exact in binary) */

double a, b, c;

int main()
{
	a = 3.0;
	b = 2.0;
	c = a + b;
	/* verify c == 5.0 using < and > */
	if (c < 5.0)
		return 1;
	if (c > 5.0)
		return 2;
	return 0;
}
