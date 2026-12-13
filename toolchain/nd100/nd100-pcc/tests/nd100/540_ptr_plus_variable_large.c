int arr[200];

int
main()
{
	int *p;
	int i;

	for (i = 0; i < 200; i = i + 1)
		arr[i] = i + 1000;

	p = arr;

	if (*(p + 150) != 1150) return 1;
	if (*(p + 199) != 1199) return 2;
	if (*(p + 128) != 1128) return 3;
	if (*(p + 127) != 1127) return 4;
	if (*(p + 126) != 1126) return 5;
	if (*(p + 0) != 1000) return 6;

	*(p + 150) = 42;
	if (arr[150] != 42) return 7;
	if (arr[149] != 1149) return 8;
	if (arr[151] != 1151) return 9;

	*(p + 199) = 99;
	if (arr[199] != 99) return 10;

	return 21;
}
