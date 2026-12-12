int data[10];

int
main()
{
	char *p;
	char *q;

	p = (char *)data;
	q = p + 5;

	if ((int)q <= (int)p) return 1;
	if ((int)q < (int)p) return 2;
	if ((int)p >= (int)q) return 3;
	if ((int)p > (int)q) return 4;
	if (!((int)q > (int)p)) return 5;
	if (!((int)q >= (int)p)) return 6;

	return 21;
}
