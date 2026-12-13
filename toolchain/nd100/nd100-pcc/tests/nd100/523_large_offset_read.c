struct big {
	int	buf[160];
	int	val;
	int	tail;
};

struct big s;

int
read_val(p)
struct big *p;
{
	return p->val;
}

int
read_tail(p)
struct big *p;
{
	return p->tail;
}

int
main()
{
	struct big *p;

	s.val = 0x1234;
	s.tail = 0x5678;
	s.buf[0] = 0x9999;
	s.buf[159] = 0xAAAA;

	p = &s;

	if (read_val(p) != 0x1234) return 1;
	if (read_tail(p) != 0x5678) return 2;
	if (s.buf[0] != 0x9999) return 3;
	if (s.buf[159] != 0xAAAA) return 4;

	return 21;
}
