/* Test: medium frame (~60 words of locals) */
int
medium_frame()
{
	int a[58];
	int i;
	for (i = 0; i < 58; i = i + 1)
		a[i] = i + 1;
	return a[0] + a[57];
}

int
main()
{
	int r;
	r = medium_frame();
	/* a[0]=1, a[57]=58, sum=59 */
	if (r != 59)
		return 1;
	return 0;
}
