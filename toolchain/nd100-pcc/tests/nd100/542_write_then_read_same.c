struct big {
	int	buf[140];
	int	a;
	int	b;
	int	c;
};

struct big s;

int
test1(p, v)
struct big *p;
int v;
{
	p->a = v;
	return p->a;
}

int
main()
{
	struct big *p;
	int r;

	s.buf[0] = 0xCAFE;
	s.a = 0;
	s.b = 0;
	s.c = 0;

	p = &s;

	r = test1(p, 100);
	if (r != 100) return 1;
	if (s.a != 100) return 2;

	r = test1(p, 200);
	if (r != 200) return 3;
	if (s.a != 200) return 4;

	p->b = p->a;
	if (s.b != 200) return 5;

	p->c = p->a + p->b;
	if (s.c != 400) return 6;

	if (s.buf[0] != 0xCAFE) return 7;

	return 21;
}
