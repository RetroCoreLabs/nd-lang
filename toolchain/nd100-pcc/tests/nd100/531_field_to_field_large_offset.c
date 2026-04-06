struct big {
	int	buf[140];
	int	src;
	int	dst;
	int	tmp;
};

struct big s;

int
copy_field(p)
struct big *p;
{
	p->dst = p->src;
	p->tmp = p->dst + 1;
	return 0;
}

int
main()
{
	struct big *p;

	s.src = 0x4321;
	s.dst = 0;
	s.tmp = 0;
	s.buf[0] = 0xDEAD;

	p = &s;
	copy_field(p);

	if (s.dst != 0x4321) return 1;
	if (s.tmp != 0x4322) return 2;
	if (s.src != 0x4321) return 3;
	if (s.buf[0] != 0xDEAD) return 4;

	return 21;
}
