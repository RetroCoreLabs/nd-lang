char arr[16];

int
byte_at(p)
char *p;
{
	return *p;
}

int
main()
{
	char *p;
	int i;

	for (i = 0; i < 16; i = i + 1)
		arr[i] = 'A' + i;

	for (i = 0; i < 16; i = i + 1)
		if (arr[i] != 'A' + i)
			return i + 1;

	p = &arr[0];
	if (*p != 'A') return 17;
	p = &arr[1];
	if (*p != 'B') return 18;
	p = &arr[7];
	if (*p != 'H') return 19;
	p = &arr[8];
	if (*p != 'I') return 20;
	p = &arr[15];
	if (*p != 'P') return 22;

	if (byte_at(&arr[3]) != 'D') return 23;
	if (byte_at(&arr[10]) != 'K') return 24;

	return 21;
}
