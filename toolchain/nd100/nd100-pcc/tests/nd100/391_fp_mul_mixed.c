/* Fix: FP mul with mixed int*float types.
 * Pattern from spline.c: m = 1.001*m*hi1/(x_ub-x_lb)
 * Multiple SCONV nodes in FP arithmetic chain.
 */
float hi1;
float x_ub, x_lb;
int m;
int result;

foo()
{
	m = 100;
	hi1 = 2.0;
	x_ub = 10.0;
	x_lb = 5.0;
	/* 1.001 * 100 * 2.0 / (10.0 - 5.0) = 40.04 -> int 40 */
	m = 1.001 * m * hi1 / (x_ub - x_lb);
	result = m;
}

main()
{
	foo();
	if (result != 40)
		return 1;
	return 0;
}
