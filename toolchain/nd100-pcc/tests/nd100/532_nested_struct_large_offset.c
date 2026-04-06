struct inner {
	int	a;
	int	b;
	int	c;
};

struct outer {
	int	buf[140];
	struct inner	sub;
	int		tail;
};

struct outer s;

int
probe(p)
struct outer *p;
{
	p->sub.a = 0x1111;
	p->sub.b = 0x2222;
	p->sub.c = 0x3333;
	p->tail = 0x4444;
	return 0;
}

int
main()
{
	struct outer *p;

	s.sub.a = 0;
	s.sub.b = 0;
	s.sub.c = 0;
	s.tail = 0;
	s.buf[0] = 0xFACE;

	p = &s;
	probe(p);

	if (s.sub.a != 0x1111) return 1;
	if (s.sub.b != 0x2222) return 2;
	if (s.sub.c != 0x3333) return 3;
	if (s.tail != 0x4444) return 4;
	if (s.buf[0] != 0xFACE) return 5;

	return 21;
}
