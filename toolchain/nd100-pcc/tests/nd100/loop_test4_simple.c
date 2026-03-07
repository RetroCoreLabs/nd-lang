int puts(const char *);

static int arr[] = { 1, 2, 3, 0 };

static int
check_arr()
{
	if (arr[0] != 1) return 0;
	if (arr[1] != 2) return 0;
	if (arr[2] != 3) return 0;
	return 1;
}

int
main()
{
	if (check_arr() == 1) return 0;
	return 1;
}
