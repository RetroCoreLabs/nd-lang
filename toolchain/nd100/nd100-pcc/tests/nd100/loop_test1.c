static int
loop_count(n)
	int n;
{
	int i;
	for (i = 0; i < n; i++)
		;
	return i;
}

int
main()
{
	int r;
	r = loop_count(4);
	if (r == 4) {
		return 0;
	}
	return 1;
}
