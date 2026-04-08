struct big {
	int	pad[140];
	int	a;
	int	b;
	int	result;
};

struct big s;

int
compute(p, mul)
struct big *p;
int mul;
{
	int v;
	v = p->a;
	p->result = v * mul;
	return 0;
}

int
main()
{
	struct big *p;

	s.a = 5;
	s.b = 0;
	s.result = 0;

	p = &s;
	compute(p, 6);
	if (s.result != 30) return 1;

	s.a = 10;
	compute(p, 7);
	if (s.result != 70) return 2;

	s.a = -3;
	compute(p, 4);
	if (s.result != -12) return 3;

	return 21;
}
