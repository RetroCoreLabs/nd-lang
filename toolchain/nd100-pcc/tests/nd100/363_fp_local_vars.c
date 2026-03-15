/* Test: multiple FP local variables */
/* Verify stack frame handles 3-word FP locals correctly */

double g;

double compute(n)
int n;
{
	double x, y, z, w;

	x = 1.5;
	y = 2.5;
	z = x * y;
	w = z + 0.25;
	/* 1.5 * 2.5 = 3.75; 3.75 + 0.25 = 4.0 */
	return w;
}

int main()
{
	g = compute(0);
	if (g < 4.0) return 1;
	if (g > 4.0) return 2;
	return 0;
}
