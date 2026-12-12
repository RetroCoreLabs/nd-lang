int data[6];

int
main()
{
	char *s, *d;

	data[0] = 0x4142;
	data[1] = 0x4344;
	data[2] = 0;
	data[3] = 0;
	data[4] = 0;
	data[5] = 0;

	s = (char *)data;
	s = s + 4;
	d = (char *)data;
	d = d + 4;
	*d++ = *--s;
	if (data[2] != 0x4400) return 1;

	data[2] = 0;
	s = (char *)data;
	s = s + 3;
	d = (char *)data;
	d = d + 5;
	*--d = *s++;
	if (data[2] != 0x4400) return 2;

	data[2] = 0;
	data[3] = 0;
	s = (char *)data;
	d = (char *)data;
	d = d + 3;
	*++d = *s++;
	if (data[2] != 0x4100) return 3;

	data[2] = 0;
	s = (char *)data;
	s = s + 1;
	d = (char *)data;
	d = d + 5;
	*d-- = *++s;
	if (data[2] != 0x0043) return 4;

	return 21;
}
