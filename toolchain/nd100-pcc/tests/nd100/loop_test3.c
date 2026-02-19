static int arr[] = { 1, 2, 3, 4 };

static int
array_sum(a, n)
	int *a;
	int n;
{
	int i, s;
	s = 0;
	for (i = 0; i < n; i++)
		s = s + a[i];
	return s;
}

int
main()
{
	if (array_sum(arr, 4) == 10) {
		return 0;
	}
	return 1;
}
