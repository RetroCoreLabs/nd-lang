static int
sum_stride(p, stride, n)
	char *p;
	int stride;
	int n;
{
	int i;
	int s;
	s = 0;
	for (i = 0; i < n; i++) {
		s = s + *p;
		p = p + stride;
	}
	return s;
}

int
main()
{
	char buf[8];
	buf[0] = 1;
	buf[1] = 2;
	buf[2] = 3;
	buf[3] = 4;
	buf[4] = 5;
	buf[5] = 6;
	buf[6] = 7;
	buf[7] = 8;
	if (sum_stride(buf, 1, 8) != 36)
		return 1;
	if (sum_stride(buf, 2, 4) != 16)
		return 2;
	return 0;
}
