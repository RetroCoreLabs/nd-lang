/* Combined assignment in if-expression with charptr deref */
/* Tests CLASSB with multiple operations in condition */
char buf[10];

int f(a, b)
char *a, *b;
{
	int x, y;
	if ((x = *a) <= (y = *b))
		return x;
	return y;
}

int main()
{
	char *p;
	int r;

	p = buf;
	*p = 5; *(p+1) = 8;

	r = f(p, p + 1);
	if (r != 5) return 1;

	r = f(p + 1, p);
	if (r != 5) return 2;

	return 0;
}
