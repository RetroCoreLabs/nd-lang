struct big {
	int	buf[130];
	int	count;
};

struct big s;

int
inc(p)
struct big *p;
{
	return ++p->count;
}

int
main()
{
	struct big *p;
	int r;

	s.count = 10;
	s.buf[0] = 0xBEEF;

	p = &s;
	r = inc(p);
	if (r != 11) return 1;
	if (s.count != 11) return 2;
	r = inc(p);
	r = inc(p);
	if (s.count != 13) return 3;
	if (s.buf[0] != 0xBEEF) return 4;

	return 21;
}
