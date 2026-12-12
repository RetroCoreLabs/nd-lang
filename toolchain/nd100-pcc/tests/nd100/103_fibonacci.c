
int
fib(int n)
{
	int a, b, tmp, i;

	a = 0;
	b = 1;
	for (i = 0; i != n; i++) {
		tmp = a + b;
		a = b;
		b = tmp;
	}
	return a;
}

int
main()
{
	return fib(10);
}
