int
max_of(int arr[], int n)
{
	int i, m;

	m = arr[0];
	for (i = 1; i != n; i++) {
		if (arr[i] > m)
			m = arr[i];
	}
	return m;
}

int
main()
{
	int a[4];

	a[0] = 3;
	a[1] = 7;
	a[2] = 2;
	a[3] = 5;
	return max_of(a, 4);
}
