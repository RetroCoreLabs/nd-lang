struct cblock {
	struct cblock *c_next;
	char c_info[30];
};

int data[20];

int
test_byte_addr(p, idx)
char *p;
int idx;
{
	char *cp;
	cp = p + idx;
	return (int)cp;
}

int
test_align(p, idx)
char *p;
int idx;
{
	char *cp;
	int n;
	cp = p + idx;
	n = (int)cp;
	return n & ~3;
}

int
main()
{
	struct cblock cb;
	char *base;
	int b0, b1, b2, b3, b4, b5;
	int diff;

	cb.c_info[0] = 'A';
	cb.c_info[1] = 'B';

	base = (char *)data;

	b0 = test_byte_addr(base, 0);
	b1 = test_byte_addr(base, 1);
	b2 = test_byte_addr(base, 2);
	b3 = test_byte_addr(base, 3);
	b4 = test_byte_addr(base, 4);
	b5 = test_byte_addr(base, 5);

	if (b1 - b0 != 1) return 1;
	if (b2 - b0 != 2) return 2;
	if (b3 - b0 != 3) return 3;
	if (b4 - b0 != 4) return 4;
	if (b5 - b0 != 5) return 5;

	diff = test_align(base, 5) - test_align(base, 4);
	if (diff != 0) return 6;
	diff = test_align(base, 8) - test_align(base, 0);
	if (diff != 8) return 7;

	return 21;
}
