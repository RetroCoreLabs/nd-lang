struct big {
	int a; int b; int c; int d;
	int e; int f; int g; int h;
	long la; long lb; long lc;
	char *cp1; char *cp2;
};

static struct big zero;

clear(fp)
register struct big *fp;
{
	*fp = zero;
}

main()
{
	struct big x;
	x.a = 99;
	x.h = 88;
	clear(&x);
	if (x.a != 0) return 1;
	if (x.h != 0) return 2;
	return 0;
}
