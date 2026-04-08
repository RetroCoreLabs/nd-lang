int data[10];

int
main()
{
	char *p;
	char *q;
	int diff;

	p = (char *)data;
	q = p + 7;

	diff = (int)q - (int)p;
	if (diff != 7) return 1;

	q = p + 1;
	diff = (int)q - (int)p;
	if (diff != 1) return 2;

	q = p + 12;
	diff = (int)q - (int)p;
	if (diff != 12) return 3;

	q = p;
	diff = (int)q - (int)p;
	if (diff != 0) return 4;

	q = p + 5;
	diff = (int)p - (int)q;
	if (diff != -5) return 5;

	return 21;
}
