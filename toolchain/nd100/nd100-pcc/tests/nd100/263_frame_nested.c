/* Test: nested calls with different frame sizes.
 * Verifies that variable NNN correctly places callee frames
 * when caller and callee have different local counts. */
int
small_func(int x)
{
	int a;
	a = x + 1;
	return a;
}

int
big_func(int x)
{
	int arr[50];
	int i, sum;
	sum = 0;
	for (i = 0; i < 50; i = i + 1) {
		arr[i] = i + x;
		sum = sum + arr[i];
	}
	/* sum = sum(i+x, i=0..49) = sum(0..49) + 50*x = 1225 + 50*x */
	return small_func(sum);
}

int
main()
{
	int r;
	r = big_func(0);
	/* big_func(0) = small_func(1225) = 1226 */
	if (r != 1226)
		return 1;
	r = big_func(1);
	/* big_func(1) = small_func(1275) = 1276 */
	if (r != 1276)
		return 2;
	return 0;
}
