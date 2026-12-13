static int
process_array(arr, len, value)
	int *arr;
	int len;
	int value;
{
	int i;

	for (i = 0; i < len; i++) {
		if (arr[i] == value)
			return i;
	}
	return -1;
}

static int
filter_array(src, dest, len, threshold)
	int *src;
	int *dest;
	int len;
	int threshold;
{
	int i;
	int j;

	j = 0;
	for (i = 0; i < len; i++) {
		if (src[i] > threshold) {
			dest[j] = src[i];
			j = j + 1;
		}
	}
	return j;
}

int
main()
{
	int arr[5];
	int dest[5];
	int result;

	arr[0] = 10;
	arr[1] = 20;
	arr[2] = 15;
	arr[3] = 25;
	arr[4] = 30;

	if (process_array(arr, 5, 20) != 1)
		return 1;

	if (process_array(arr, 5, 99) != -1)
		return 2;

	result = filter_array(arr, dest, 5, 15);
	if (result != 3)
		return 3;

	if (dest[0] != 20 || dest[1] != 25 || dest[2] != 30)
		return 4;

	return 0;
}
