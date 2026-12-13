int
get_nth(int *p, int n)
{
	return *(p + n);
}

int
main()
{
	int arr[4];

	arr[0] = 10;
	arr[1] = 20;
	arr[2] = 30;
	arr[3] = 40;
	return get_nth(arr, 2);
}
