/* Bug 027 variant: DIV in LHS index + function call RHS.
 * data[base/stride + k] = compute(k) where compute() returns
 * a value in A that would be clobbered by RDIV.
 */
static int data[100];

int compute(x) int x; { return x * 10 + 1; }

fill(base, stride, n) int base, stride, n; {
	int k;
	for (k = 0; k < n; k++)
		data[base / stride + k] = compute(k);
}

main()
{
	int i;
	for (i = 0; i < 100; i++) data[i] = 0;

	fill(20, 4, 3);

	if (data[5] != 1) return 1;
	if (data[6] != 11) return 2;
	if (data[7] != 21) return 3;
	return 0;
}
