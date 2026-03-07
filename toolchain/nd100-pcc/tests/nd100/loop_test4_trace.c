int printf(const char *, ...);

static int name_a[] = { 1, 2, 3, 0 };
static int name_b[] = { 1, 2, 3, 0 };

static int
match(a, n, b)
	int *a;
	int n;
	int *b;
{
	int i;
	for (i = 0; i < n; i++) {
		int ai = a[i];
		int bi = b[i];
		printf("i=%d: a[i]=%d b[i]=%d match=%d\n", i, ai, bi, (ai == bi));
		if (ai != bi) {
			printf("  MISMATCH, returning 0\n");
			return 0;
		}
	}
	printf("All match, returning 1\n");
	return 1;
}

int
main()
{
	int result;
	result = match(name_a, 3, name_b);
	printf("match returned: %d\n", result);
	if (result == 1) {
		printf("Result is 1, returning 0\n");
		return 0;
	}
	printf("Result is not 1, returning 1\n");
	return 1;
}
