/* Test: function with both locals and outgoing args.
 * Verifies stkcallpos is computed correctly when
 * both p2maxautooff and maxargsz contribute to NNN. */
int
add5(int a, int b, int c, int d, int e)
{
	return a + b + c + d + e;
}

int
caller()
{
	int arr[40];
	int i, sum;
	for (i = 0; i < 40; i = i + 1)
		arr[i] = i + 1;
	sum = add5(arr[0], arr[9], arr[19], arr[29], arr[39]);
	/* add5(1, 10, 20, 30, 40) = 101 */
	return sum;
}

int
main()
{
	int r;
	r = caller();
	if (r != 101)
		return 1;
	return 0;
}
