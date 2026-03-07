int printf(const char *, ...);

static int arr_a[] = { 1, 2, 3, 0 };
static int arr_b[] = { 1, 2, 3, 0 };

static int
match(a, n, b)
	int *a;
	int n;
	int *b;
{
	int i;
	for (i = 0; i < n; i++) {
		if (a[i] != b[i]) {
			return 0;
		}
	}
	return 1;
}

int
main()
{
	int result;
	result = match(arr_a, 3, arr_b);
	if (result == 1) return 0;
	return 1;
}
