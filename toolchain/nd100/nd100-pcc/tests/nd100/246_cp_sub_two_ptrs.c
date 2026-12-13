/* Two charptr deref in comparison (tests CLASSB with 2 live charptrss) */
char buf[10];

int f(a, b)
char *a, *b;
{
	if (*a <= *b)
		return *a;
	return *b;
}

int main()
{
	char *p;
	int r;

	p = buf;
	*p = 3; *(p+1) = 7;

	r = f(p, p + 1);
	if (r != 3) return 1;

	r = f(p + 1, p);
	if (r != 3) return 2;

	return 0;
}
