int
main()
{
	int arr[4];
	int *p;
	int *q;
	p = arr;
	q = arr + 2;
	if (!(p < q))
		return 1;
	if (!(p <= q))
		return 2;
	if (p > q)
		return 3;
	if (q < p)
		return 4;
	if (!(q > p))
		return 5;
	q = arr;
	if (!(p <= q))
		return 6;
	if (!(p >= q))
		return 7;
	return 0;
}
