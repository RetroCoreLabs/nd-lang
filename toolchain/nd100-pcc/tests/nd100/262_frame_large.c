/* Test: large frame (~120 words of locals, near limit) */
int
large_frame()
{
	int a[115];
	int i;
	for (i = 0; i < 115; i = i + 1)
		a[i] = i;
	return a[0] + a[114];
}

int
main()
{
	int r;
	r = large_frame();
	/* a[0]=0, a[114]=114, sum=114 */
	if (r != 114)
		return 1;
	return 0;
}
