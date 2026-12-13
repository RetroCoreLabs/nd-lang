static int arr[] = { 1, 2, 3, 4 };

static int
get_first_element(a)
	int *a;
{
	return a[0];
}

int
main()
{
	if (get_first_element(arr) == 1) {
		return 0;
	}
	return 1;
}
