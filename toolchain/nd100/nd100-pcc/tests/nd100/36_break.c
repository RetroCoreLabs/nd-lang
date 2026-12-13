int
find_first(int target)
{
	int i;

	for (i = 0; i != 100; i++) {
		if (i == target)
			break;
	}
	return i;
}

int
main()
{
	return find_first(7);
}
