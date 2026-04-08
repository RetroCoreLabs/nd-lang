struct rec {
	int	addr;
	int	pad;
};

int data[10];
struct rec r;

int
main()
{
	char *p;

	p = (char *)data;

	r.addr = (int)p;
	r.pad = (int)(p + 4);

	if (r.pad - r.addr != 4) return 1;

	r.addr = (int)(p + 1);
	r.pad = (int)(p + 7);
	if (r.pad - r.addr != 6) return 2;

	return 21;
}
