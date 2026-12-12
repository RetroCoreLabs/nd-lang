struct big {
	int	buf[140];
	int	val;
};

struct big s;

int
get_val(p)
struct big *p;
{
	return p->val;
}

int
get_plus(p, n)
struct big *p;
int n;
{
	return p->val + n;
}

int
main()
{
	struct big *p;

	s.val = 42;
	s.buf[0] = 0x4444;

	p = &s;

	if (get_val(p) != 42) return 1;
	if (get_plus(p, 10) != 52) return 2;
	if (get_plus(p, 100) != 142) return 3;
	if (s.buf[0] != 0x4444) return 4;

	return 21;
}
