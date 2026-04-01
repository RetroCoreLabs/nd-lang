int
read_byte(p)
char *p;
{
	return *p;
}

int
add_bytes(a, b)
char *a;
char *b;
{
	return *a + *b;
}

int data[3];

int
main()
{
	char *s, *d;
	int r;

	data[0] = 0x4142;
	data[1] = 0x4344;
	data[2] = 0x4546;

	s = (char *)data;
	r = read_byte(s);
	if (r != 0x41) return 1;

	s = (char *)data;
	s = s + 1;
	r = read_byte(s);
	if (r != 0x42) return 2;

	s = (char *)data;
	d = (char *)data;
	d = d + 2;
	r = add_bytes(s, d);
	if (r != 0x41 + 0x43) return 3;

	s = (char *)data;
	d = s + 4;
	r = add_bytes(s, d);
	if (r != 0x41 + 0x45) return 4;

	s = (char *)data;
	r = add_bytes(s, s + 1);
	if (r != 0x41 + 0x42) return 5;

	return 21;
}
