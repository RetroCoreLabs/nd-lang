/* Test: complex chained FP operations */
/* Quadratic: ax^2 + bx + c where a=2, b=3, x=5, c=1 */
/* 2*25 + 3*5 + 1 = 50 + 15 + 1 = 66 */

double a, b, c, x, r, tmp;

int main()
{
	a = 2.0;
	b = 3.0;
	c = 1.0;
	x = 5.0;

	/* r = a * x * x = 2 * 5 * 5 = 50 */
	r = a * x;
	r = r * x;

	/* tmp = b * x = 3 * 5 = 15 */
	tmp = b * x;

	/* r = r + tmp + c = 50 + 15 + 1 = 66 */
	r = r + tmp;
	r = r + c;

	if (r < 66.0) return 1;
	if (r > 66.0) return 2;
	return 0;
}
