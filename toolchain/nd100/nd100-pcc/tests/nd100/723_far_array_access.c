/*
 * Test 723: Array spanning near/far zones with indexed access.
 * int arr[120] where elements at different offsets land in
 * both near and far zones due to stack-down layout.
 *
 * Checks:
 *  1 - arr[0] wrong
 *  2 - arr[59] wrong (mid)
 *  3 - arr[119] wrong (last)
 *  4 - loop sum wrong
 *  5 - array after function call wrong
 * 50 - all pass
 */

int sink;
int nop(x) int x; { sink = x; return x; }

int test_array()
{
	int arr[120];
	/* 120 + 8 + 5 = 133, well into spill territory */
	int i, sum;

	arr[0] = 10;
	arr[59] = 20;
	arr[119] = 30;

	if (arr[0] != 10) return 1;
	if (arr[59] != 20) return 2;
	if (arr[119] != 30) return 3;

	/* fill and sum a portion */
	sum = 0;
	i = 0;
	while (i < 10) {
		arr[i] = i + 1;
		i = i + 1;
	}
	i = 0;
	while (i < 10) {
		sum = sum + arr[i];
		i = i + 1;
	}
	/* sum = 1+2+...+10 = 55 */
	if (sum != 55) return 4;

	nop(0);
	if (arr[9] != 10) return 5;

	return 50;
}

int main()
{
	return test_array();
}
