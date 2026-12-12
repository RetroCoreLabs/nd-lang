int
test_2d()
{
	int a[3][3];
	int i, j, s;

	s = 1;
	for (i = 0; i != 3; i++)
		for (j = 0; j != 3; j++) {
			a[i][j] = s;
			s++;
		}
	return a[1][2];
}

int
main()
{
	return test_2d();
}
