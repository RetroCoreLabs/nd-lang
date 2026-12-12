static int
nested(rows, cols)
	int rows;
	int cols;
{
	int i, j, c;
	c = 0;
	for (i = 0; i < rows; i++) {
		for (j = 0; j < cols; j++)
			c = c + 1;
	}
	return c;
}

int
main()
{
	if (nested(4, 4) == 16) {
		return 0;
	}
	return 1;
}
