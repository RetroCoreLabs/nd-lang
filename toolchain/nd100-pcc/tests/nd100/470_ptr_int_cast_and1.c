static int allocs_raw[5];
static int *allocs;

main()
{
	int expect_even;
	int addr;

	addr = (int)allocs_raw;
	expect_even = !(addr & 1);

	if ((int)allocs_raw & 1)
		allocs = &allocs_raw[1];
	else
		allocs = &allocs_raw[0];

	if (expect_even) {
		if (allocs != &allocs_raw[0])
			return 1;
	} else {
		if (allocs != &allocs_raw[1])
			return 2;
	}

	if ((int)allocs & 1)
		return 3;

	return 0;
}
