int data[10];

int
double_it(n)
int n;
{
	return n * 2;
}

int
sum(a, b)
int a;
int b;
{
	return a + b;
}

int
main()
{
	char *p;
	int r;

	p = (char *)data;

	r = double_it((int)(p + 0));
	if (r != (int)p * 2) return 1;

	r = sum((int)p, (int)(p + 5));
	if (r != (int)p + (int)p + 5) return 2;

	r = sum((int)(p + 2), (int)(p + 3));
	if (r - (int)p - (int)p != 5) return 3;

	return 21;
}
