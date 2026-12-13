struct at_128 {
	int	buf[128];
	int	a;
	int	b;
	int	c;
};

struct at_128 s;

int
probe(p)
struct at_128 *p;
{
	p->a = 0x1111;
	p->b = 0x2222;
	p->c = 0x3333;
	return 0;
}

int
main()
{
	struct at_128 *p;
	int i;

	for (i = 0; i < 128; i = i + 1)
		s.buf[i] = 0;
	s.a = 0;
	s.b = 0;
	s.c = 0;

	p = &s;
	probe(p);

	if (s.a != 0x1111) return 1;
	if (s.b != 0x2222) return 2;
	if (s.c != 0x3333) return 3;
	for (i = 0; i < 128; i = i + 1)
		if (s.buf[i] != 0)
			return 4;

	return 21;
}
