/* Test: recursive function with moderate locals.
 * Exercises the variable-NNN stack correctly placing
 * many frames on top of each other. */
int
recurse(int n)
{
	int local[10];
	int i;
	if (n <= 0)
		return 0;
	/* store pattern in locals to detect corruption */
	for (i = 0; i < 10; i = i + 1)
		local[i] = n * 10 + i;
	i = recurse(n - 1);
	/* verify locals weren't corrupted */
	if (local[0] != n * 10)
		return 99;
	if (local[9] != n * 10 + 9)
		return 98;
	return i + n;
}

int
main()
{
	int r;
	r = recurse(10);
	/* sum of 1..10 = 55 */
	if (r != 55)
		return 1;
	return 0;
}
