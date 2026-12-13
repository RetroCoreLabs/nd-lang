struct big {
	int	buf[140];
	int	val;
};

struct big s;

int
main()
{
	struct big *p;
	int i;

	i = 2;
	p = &s;
	p->val = (i + 1) * 10;
	if (s.val != 30) return 1;

	i = 5;
	p->val = (i + 1) * 7;
	if (s.val != 42) return 2;

	i = 3;
	p->val = i * 100;
	if (s.val != 300) return 3;

	return 21;
}
