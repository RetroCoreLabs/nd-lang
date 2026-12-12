static int
loop_test(arr, len)
	int *arr;
	int len;
{
	int i;
	int sum;

	sum = 0;
	for (i = 0; i < len; i++) {
		sum = sum + arr[i];
	}
	return sum;
}

static int
nested_loop_test(matrix, rows, cols)
	int *matrix;
	int rows;
	int cols;
{
	int i;
	int j;
	int result;

	result = 0;
	for (i = 0; i < rows; i++) {
		for (j = 0; j < cols; j++) {
			result = result + 1;
		}
	}
	return result;
}

int
main()
{
	int arr[4];
	int matrix[9];
	int i;

	arr[0] = 10;
	arr[1] = 20;
	arr[2] = 30;
	arr[3] = 40;

	if (loop_test(arr, 4) != 100)
		return 1;

	if (loop_test(arr, 2) != 30)
		return 2;

	i = 0;
	for (i = 0; i < 3; i++) {
		matrix[i] = i;
	}

	if (nested_loop_test(matrix, 3, 3) != 9)
		return 3;

	return 0;
}
