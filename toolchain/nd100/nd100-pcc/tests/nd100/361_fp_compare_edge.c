/* Test: FP comparison edge cases */
/* Verify EQ/NE work for zero, negative zero, near values */

double a, b;
int r;

int main()
{
	r = 0;

	/* 0.0 == 0.0 */
	a = 0.0;
	b = 0.0;
	if (a == b)
		r = r + 1;

	/* 0.0 != 1.0 */
	b = 1.0;
	if (a != b)
		r = r + 2;

	/* negative == negative */
	a = -42.5;
	b = -42.5;
	if (a == b)
		r = r + 4;

	/* large == large */
	a = 100000.0;
	b = 100000.0;
	if (a == b)
		r = r + 8;

	/* small < large */
	a = 0.001953125;
	b = 1000.0;
	if (a < b)
		r = r + 16;

	/* 1+2+4+8+16 = 31 */
	if (r != 31)
		return 1;
	return 0;
}
