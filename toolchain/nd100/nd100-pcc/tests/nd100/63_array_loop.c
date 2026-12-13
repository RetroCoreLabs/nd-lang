int
sum_array(int *arr, int n)
{
	int i, s;

	s = 0;
	for (i = 0; i != n; i++)
		s += arr[i];
	return s;
}

int
main()
{
	int a[4];

	a[0] = 1;
	a[1] = 2;
	a[2] = 3;
	a[3] = 4;
	return sum_array(a, 4);
}
