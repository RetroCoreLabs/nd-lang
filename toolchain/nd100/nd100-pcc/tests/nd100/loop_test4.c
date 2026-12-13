static int name_a[] = { 117, 110, 105, 120, 0 };
static int name_b[] = { 117, 110, 105, 120, 0 };

static int
match(a, n, b)
	int *a;
	int n;
	int *b;
{
	int i;
	for (i = 0; i < n; i++) {
		if (a[i] != b[i])
			return 0;
	}
	return 1;
}

int
main()
{
	if (match(name_a, 4, name_b) == 1) {
		return 0;
	}
	return 1;
}
