void
fill(int *arr, int n, int val)
{
	int i;

	for (i = 0; i != n; i++)
		arr[i] = val;
}

int
main()
{
	int a[4];

	fill(a, 4, 7);
	return a[2];
}
