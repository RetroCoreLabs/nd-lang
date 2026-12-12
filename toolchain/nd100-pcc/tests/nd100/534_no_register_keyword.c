struct big {
	int	buf[150];
	int	a;
	int	b;
};

struct big s;

int
probe(p)
struct big *p;
{
	p->a = 0x5A5A;
	p->b = 0xA5A5;
	return 0;
}

int
main()
{
	struct big *p;

	s.a = 0;
	s.b = 0;
	s.buf[0] = 0xFFFF;

	p = &s;
	probe(p);

	if (s.a != 0x5A5A) return 1;
	if (s.b != 0xA5A5) return 2;
	if (s.buf[0] != 0xFFFF) return 3;

	return 21;
}
