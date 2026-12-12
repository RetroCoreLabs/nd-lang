struct big {
	int	buf[140];
	int	a;
	int	b;
	int	c;
	int	d;
	int	sum;
};

struct big s;

int
probe(p)
struct big *p;
{
	int i;

	for (i = 0; i < 3; i = i + 1) {
		p->a = i * 10 + 1;
		p->b = i * 10 + 2;
		p->c = i * 10 + 3;
		p->d = i * 10 + 4;
	}
	p->sum = p->a + p->b + p->c + p->d;
	return 0;
}

int
main()
{
	struct big *p;

	s.buf[0] = 0x1234;

	p = &s;
	probe(p);

	if (s.a != 21) return 1;
	if (s.b != 22) return 2;
	if (s.c != 23) return 3;
	if (s.d != 24) return 4;
	if (s.sum != 21 + 22 + 23 + 24) return 5;
	if (s.buf[0] != 0x1234) return 6;

	return 21;
}
