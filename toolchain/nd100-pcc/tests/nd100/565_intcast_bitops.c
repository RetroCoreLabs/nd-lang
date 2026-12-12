int data[10];

int
main()
{
	char *p;
	int v0, v1, v2, v3;

	p = (char *)data;

	v0 = (int)(p + 0) | 0x40;
	v1 = (int)(p + 1) | 0x40;
	if ((v1 & ~0x40) - (v0 & ~0x40) != 1) return 1;

	v2 = (int)(p + 2) ^ 1;
	v3 = (int)(p + 3) ^ 1;
	if (v2 - v3 != ((int)(p + 2) ^ 1) - ((int)(p + 3) ^ 1)) return 2;

	v0 = (int)(p + 4) & 0xFF;
	v1 = (int)(p + 5) & 0xFF;
	if (v1 - v0 != 1 && v1 - v0 != -255) return 3;

	return 21;
}
