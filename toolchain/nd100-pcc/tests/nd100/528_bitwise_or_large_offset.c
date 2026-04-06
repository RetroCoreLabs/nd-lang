struct big {
	int	buf[140];
	int	flags;
};

struct big s;

int
set_bit(p, mask)
struct big *p;
int mask;
{
	p->flags = p->flags | mask;
	return 0;
}

int
main()
{
	struct big *p;

	s.buf[0] = 0x1234;
	s.flags = 0;

	p = &s;
	set_bit(p, 0x01);
	set_bit(p, 0x02);
	set_bit(p, 0x10);
	set_bit(p, 0x80);

	if (s.flags != 0x93) return 1;
	if (s.buf[0] != 0x1234) return 2;

	return 21;
}
