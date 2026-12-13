int data[10];

int
main()
{
	char *p;
	char *q;

	p = (char *)data;

	q = p;
	if ((int)p != (int)q) return 1;

	q = p + 1;
	if ((int)p == (int)q) return 2;
	if ((int)q != (int)p + 1) return 3;

	q = p + 2;
	if ((int)p == (int)q) return 4;

	q = p;
	if ((int)p != (int)q) return 5;

	return 21;
}
