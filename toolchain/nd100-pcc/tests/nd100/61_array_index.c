int
get_elem(int *arr, int idx)
{
	return arr[idx];
}

int
main()
{
	int a[5];

	a[0] = 100;
	a[1] = 200;
	a[2] = 300;
	a[3] = 400;
	a[4] = 500;
	return get_elem(a, 3);
}
