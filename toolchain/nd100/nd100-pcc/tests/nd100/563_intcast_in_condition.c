int data[10];

int
classify(p)
char *p;
{
	if (((int)p & 1) == 0)
		return 0;
	return 1;
}

int
main()
{
	char *base;
	int hits;
	int i;

	base = (char *)data;
	hits = 0;

	for (i = 0; i < 8; i = i + 1) {
		if (classify(base + i) == 0)
			hits = hits + 1;
	}

	if (hits != 4) return 1;

	if (classify(base + 0) != 0) return 2;
	if (classify(base + 1) != 1) return 3;
	if (classify(base + 2) != 0) return 4;
	if (classify(base + 3) != 1) return 5;

	return 21;
}
