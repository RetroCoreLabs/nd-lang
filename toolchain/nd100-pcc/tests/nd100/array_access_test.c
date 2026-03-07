static int arr[] = { 42 };

static int
load_direct()
{
	return arr[0];
}

int
main()
{
	int result;
	result = load_direct();
	if (result == 42) {
		return 0;
	}
	return 1;
}
