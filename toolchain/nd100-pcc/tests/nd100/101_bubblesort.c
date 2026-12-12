
void
sort(int *a, int n)
{
	int i, j, tmp;

	for (i = 0; i != n - 1; i++) {
		for (j = 0; j != n - 1 - i; j++) {
			if (a[j] > a[j + 1]) {
				tmp = a[j];
				a[j] = a[j + 1];
				a[j + 1] = tmp;
			}
		}
	}
}

int
main()
{
	int arr[5];

	arr[0] = 5;
	arr[1] = 3;
	arr[2] = 1;
	arr[3] = 4;
	arr[4] = 2;
	sort(arr, 5);
	return arr[0] + arr[4];
}
