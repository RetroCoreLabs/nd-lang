struct big {
	int	buf[140];
	long	lval;
	int	tail;
};

struct big s;

int
set_long(p, hi, lo)
struct big *p;
int hi;
int lo;
{
	long v;
	v = hi;
	v = v * 65536L;
	v = v + lo;
	p->lval = v;
	return 0;
}

int
main()
{
	struct big *p;

	s.lval = 0;
	s.tail = 0x9999;
	s.buf[0] = 0x1111;

	p = &s;
	set_long(p, 0x1234, 0x5678);

	if (p->lval != 0x12345678L) return 1;
	if (s.tail != 0x9999) return 2;
	if (s.buf[0] != 0x1111) return 3;

	return 21;
}
