int data[200];

int
main()
{
	char *base;
	int b0, b127, b128, b129, b200, b399;

	base = (char *)data;

	b0   = (int)(base + 0);
	b127 = (int)(base + 127);
	b128 = (int)(base + 128);
	b129 = (int)(base + 129);
	b200 = (int)(base + 200);
	b399 = (int)(base + 399);

	if (b127 - b0 != 127) return 1;
	if (b128 - b0 != 128) return 2;
	if (b129 - b0 != 129) return 3;
	if (b200 - b0 != 200) return 4;
	if (b399 - b0 != 399) return 5;
	if (b128 - b127 != 1) return 6;
	if (b399 - b200 != 199) return 7;

	return 21;
}
