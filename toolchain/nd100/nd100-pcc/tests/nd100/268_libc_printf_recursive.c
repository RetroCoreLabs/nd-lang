/* Test: printf called from recursive function.
 * Each recursion level has locals + calls printf,
 * stacking many variable-NNN frames. Detects if
 * csav miscomputes frame placement at depth. */
extern int printf();
extern int exit();

int depth_ok;

int
recurse(int n)
{
	int local[20];
	int i;
	if (n <= 0)
		return 0;
	/* fill locals to detect corruption */
	for (i = 0; i < 20; i = i + 1)
		local[i] = n * 100 + i;
	printf("d=%d\n", n);
	i = recurse(n - 1);
	/* verify locals survived the recursive call + printf */
	if (local[0] != n * 100)
		return -1;
	if (local[19] != n * 100 + 19)
		return -1;
	depth_ok = depth_ok + 1;
	return i + n;
}

int
main()
{
	int r;
	depth_ok = 0;
	r = recurse(5);
	/* sum 1+2+3+4+5 = 15 */
	if (r != 15)
		exit(1);
	/* all 5 levels verified locals */
	if (depth_ok != 5)
		exit(2);
	exit(0);
}
