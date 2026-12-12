struct big {
	int	buf[140];
	int	val;
	int	flag;
};

struct big s;

int
identity(x)
int x;
{
	return x;
}

int
add_two(a, b)
int a;
int b;
{
	return a + b;
}

int
main()
{
	struct big *p;
	int r;

	s.val = 0x1234;
	s.flag = 0x5678;
	s.buf[0] = 0xEEEE;

	p = &s;
	r = identity(p->val);
	if (r != 0x1234) return 1;

	r = identity(p->flag);
	if (r != 0x5678) return 2;

	r = add_two(p->val, p->flag);
	if (r != 0x1234 + 0x5678) return 3;

	if (s.buf[0] != 0xEEEE) return 4;

	return 21;
}
