static int
compare_arrays(a, b)
	int *a;
	int *b;
{
	int i;
	for (i = 0; i < 4; i++) {
		if (a[i] != b[i])
			return 1;
	}
	return 0;
}

int
main()
{
	int arr[4];
	int cmp[4];
	
	arr[0] = 1000; arr[1] = 2000; arr[2] = 3000; arr[3] = 4000;
	cmp[0] = 5000; cmp[1] = 5000; cmp[2] = 5000; cmp[3] = 5000;
	
	if (compare_arrays(arr, cmp) != 1)
		return 1;
	
	return 0;
}
