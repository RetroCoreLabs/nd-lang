struct cblock {
	int	c_pad[200];
	char	c_data[8];
};

struct cblock cb;

int
get_addr(p, i)
struct cblock *p;
int i;
{
	return (int)&p->c_data[i];
}

int
main()
{
	struct cblock *p;
	int a0, a1, a2, a7;

	p = &cb;
	a0 = get_addr(p, 0);
	a1 = get_addr(p, 1);
	a2 = get_addr(p, 2);
	a7 = get_addr(p, 7);

	if (a1 - a0 != 1) return 1;
	if (a2 - a0 != 2) return 2;
	if (a7 - a0 != 7) return 3;
	if (a7 - a2 != 5) return 4;

	return 21;
}
