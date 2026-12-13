void
swap(int *a, int *b)
{
	int tmp;

	tmp = *a;
	*a = *b;
	*b = tmp;
}

int
main()
{
	int x, y;

	x = 1;
	y = 2;
	swap(&x, &y);
	return x;
}
