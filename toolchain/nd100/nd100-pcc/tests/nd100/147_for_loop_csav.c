static int
namecmp(dname, namlen, expected)
	int *dname;
	int namlen;
	int *expected;
{
	int i;
	for (i = 0; i < namlen; i++) {
		if (dname[i] != expected[i])
			return 1;
	}
	if (expected[namlen] != 0)
		return 1;
	return 0;
}

int
main()
{
	int arr1[5];
	int arr2[5];

	arr1[0] = 117;
	arr1[1] = 110;
	arr1[2] = 105;
	arr1[3] = 120;
	arr1[4] = 0;

	arr2[0] = 117;
	arr2[1] = 110;
	arr2[2] = 105;
	arr2[3] = 120;
	arr2[4] = 0;

	if (namecmp(arr1, 4, arr2) != 0)
		return 1;

	arr1[0] = 99;
	if (namecmp(arr1, 4, arr2) != 1)
		return 2;

	arr1[0] = 117;
	arr1[1] = 111;
	if (namecmp(arr1, 4, arr2) != 1)
		return 3;

	arr1[1] = 110;
	arr1[3] = 121;
	if (namecmp(arr1, 4, arr2) != 1)
		return 4;

	return 0;
}
