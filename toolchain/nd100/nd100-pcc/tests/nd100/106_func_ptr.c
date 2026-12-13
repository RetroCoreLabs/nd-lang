
int
add(int a, int b)
{
	return a + b;
}

int
sub(int a, int b)
{
	return a - b;
}

int
apply(int (*fn)(int, int), int x, int y)
{
	return fn(x, y);
}

int
main()
{
	int r;

	r = apply(add, 10, 5);
	r += apply(sub, 20, 7);
	return r;
}
