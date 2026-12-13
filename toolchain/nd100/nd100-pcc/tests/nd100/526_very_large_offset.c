struct huge {
	int	buf[500];
	int	a;
	int	b;
};

struct huge s;

int
probe(p)
struct huge *p;
{
	p->a = 0xABCD;
	p->b = 0xDCBA;
	return 0;
}

int
main()
{
	struct huge *p;

	s.buf[0] = 0x1111;
	s.buf[499] = 0x2222;
	s.a = 0;
	s.b = 0;

	p = &s;
	probe(p);

	if (s.a != 0xABCD) return 1;
	if (s.b != 0xDCBA) return 2;
	if (s.buf[0] != 0x1111) return 3;
	if (s.buf[499] != 0x2222) return 4;

	return 21;
}
