int data[3];

int
read_byte(p)
char *p;
{
	return *p;
}

char *
advance(p, n)
char *p;
int n;
{
	return p + n;
}

int
sum_two(a, b)
char *a;
char *b;
{
	return *a + *b;
}

int
main()
{
	char *p, *q;

	data[0] = 0x4142;
	data[1] = 0x4344;
	data[2] = 0x4546;

	p = (char *)data;

	if (read_byte(p) != 0x41) return 1;

	q = advance(p, 3);
	if (read_byte(q) != 0x44) return 2;

	q = advance(p, 0);
	if (read_byte(q) != 0x41) return 3;

	if (sum_two(p, p + 1) != 0x41 + 0x42) return 4;

	q = advance(p, 5);
	if (sum_two(p, q) != 0x41 + 0x46) return 5;

	return 21;
}
