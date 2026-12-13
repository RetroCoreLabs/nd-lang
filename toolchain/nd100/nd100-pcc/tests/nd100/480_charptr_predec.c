int
backward_copy(s, d, n)
char *s;
char *d;
int n;
{
	s = s + n;
	d = d + n;
	while (n > 0) {
		*--d = *--s;
		n = n - 1;
	}
	return 0;
}

int arr[4];

int
main()
{
	char *sp, *dp;
	int *ip;

	ip = arr;
	ip[0] = 0x4142;
	ip[1] = 0x4344;

	sp = (char *)arr;
	dp = sp + 4;

	backward_copy(sp, dp, 4);

	if (ip[2] != 0x4142) return 1;
	if (ip[3] != 0x4344) return 2;

	return 21;
}
