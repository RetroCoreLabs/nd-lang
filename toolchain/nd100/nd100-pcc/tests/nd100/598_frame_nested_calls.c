int
inner(x)
int x;
{
	int a, b, c, d, e;
	a = x + 1;
	b = a + 2;
	c = b + 3;
	d = c + 4;
	e = d + 5;
	return e;
}

int
middle(x)
int x;
{
	int p, q, r, s, t;
	p = inner(x);
	q = inner(x + 1);
	r = inner(x + 2);
	s = inner(x + 3);
	t = inner(x + 4);
	return p + q + r + s + t;
}

int
main()
{
	int total;
	total = middle(0);
	if (total != 5*15 + (0+1+2+3+4)) return 1;
	return 21;
}
