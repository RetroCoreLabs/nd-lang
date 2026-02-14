int
sum_bytes(char *p, int n)
{
	int i, s;

	s = 0;
	for (i = 0; i != n; i++)
		s += p[i];
	return s;
}

int
main()
{
	char buf[3];

	buf[0] = 10;
	buf[1] = 20;
	buf[2] = 30;
	return sum_bytes(buf, 3);
}
