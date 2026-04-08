int data[10];

int
main()
{
	char *p;
	char *base;
	int i;
	int prev;
	int curr;

	base = (char *)data;
	p = base;
	prev = (int)p;

	for (i = 1; i <= 8; i = i + 1) {
		p = base + i;
		curr = (int)p;
		if (curr - prev != 1) return i;
		prev = curr;
	}

	return 21;
}
