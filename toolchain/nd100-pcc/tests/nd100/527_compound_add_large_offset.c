struct big {
	int	buf[150];
	int	counter;
};

struct big s;

int
bump(p)
struct big *p;
{
	p->counter = p->counter + 1;
	return 0;
}

int
main()
{
	struct big *p;
	int i;

	for (i = 0; i < 150; i = i + 1)
		s.buf[i] = 0;
	s.counter = 100;

	p = &s;
	bump(p);
	bump(p);
	bump(p);
	bump(p);
	bump(p);

	if (s.counter != 105) return 1;
	for (i = 0; i < 150; i = i + 1)
		if (s.buf[i] != 0)
			return 2;

	return 21;
}
