int
main()
{
	int arr[5];
	int *p;
	int *q;
	int d;
	p = arr;
	q = arr + 4;
	d = q - p;
	if (d != 4)
		return 1;
	q = arr + 1;
	d = q - p;
	if (d != 1)
		return 2;
	d = p - q;
	if (d != -1)
		return 3;
	return 0;
}
