static int
intcmp(dname, expected, namlen)
	int *dname;
	int *expected;
	int namlen;
{
	int i;
	for (i = 0; i < namlen; i++) {
		if (dname[i] != expected[i])
			return 1;
	}
	return 0;
}

int
main()
{
	int arr1[4];
	int arr2[4];
	
	arr1[0] = 100; arr1[1] = 200; arr1[2] = 300; arr1[3] = 400;
	arr2[0] = 100; arr2[1] = 200; arr2[2] = 300; arr2[3] = 400;
	
	if (intcmp(arr1, arr2, 4) != 0)
		return 1;
	
	return 0;
}
