int
pressure(char *s, int n)
{
	int i, sum;

	sum = 0;
	for (i = 0; i != n; i++) {
		sum += s[i];
	}
	return sum;
}

int
main()
{
	return pressure("ABC", 3);
}
