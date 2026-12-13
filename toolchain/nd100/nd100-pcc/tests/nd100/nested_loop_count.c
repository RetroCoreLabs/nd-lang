int
count_test()
{
	int cnt;
	int i, j;

	cnt = 0;
	for (i = 0; i < 10; i++) {
		for (j = 0; j < 10; j++) {
			cnt++;
		}
	}
	return cnt;
}

int
main()
{
	if (count_test() == 100) {
		return 0;
	} else {
		return 1;
	}
}
