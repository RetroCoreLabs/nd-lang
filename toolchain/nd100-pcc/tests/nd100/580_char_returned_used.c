unsigned char
get_byte(idx)
int idx;
{
	if (idx == 0) return 'A';
	if (idx == 1) return 'B';
	if (idx == 2) return 'C';
	return '?';
}

int
main()
{
	unsigned char c;
	int v;

	c = get_byte(0);
	if (c != 'A') return 1;

	c = get_byte(2);
	if (c != 'C') return 2;

	v = get_byte(1);
	if (v != 'B') return 3;

	return 21;
}
