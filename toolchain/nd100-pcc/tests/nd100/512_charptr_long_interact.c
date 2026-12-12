int data[3];

int
sum_bytes(p, n)
char *p;
int n;
{
	int total;

	total = 0;
	while (n > 0) {
		total = total + *p;
		p = p + 1;
		n = n - 1;
	}
	return total;
}

int
main()
{
	char *p;
	int sum;

	data[0] = 0x0102;
	data[1] = 0x0304;
	data[2] = 0x0506;

	p = (char *)data;
	sum = sum_bytes(p, 6);
	if (sum != 1 + 2 + 3 + 4 + 5 + 6) return 1;

	p = (char *)data;
	sum = sum_bytes(p, 2);
	if (sum != 1 + 2) return 2;

	p = (char *)data;
	p = p + 4;
	sum = sum_bytes(p, 2);
	if (sum != 5 + 6) return 3;

	return 21;
}
