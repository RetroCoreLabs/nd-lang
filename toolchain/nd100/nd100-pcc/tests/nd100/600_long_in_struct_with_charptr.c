struct rec {
	long l;
	char *cp;
	int n;
};

int data[10];

int
main()
{
	struct rec r;

	r.l = 12345L;
	r.cp = (char *)data;
	r.n = 42;

	if (r.l != 12345L) return 1;
	if (r.cp == 0) return 2;
	if (r.n != 42) return 3;

	r.l = r.l + 1L;
	if (r.l != 12346L) return 4;

	r.n = r.n + 1;
	if (r.n != 43) return 5;

	return 21;
}
