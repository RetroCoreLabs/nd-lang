/*
 * Test 733: Loop-intensive code with far-zone loop variables.
 * Loop counter and accumulator in far zone, iterated many times.
 * Tests that repeated far-zone load/store in tight loop works.
 *
 * Checks:
 *  1 - simple loop count wrong
 *  2 - nested loop wrong
 *  3 - while loop with far condition wrong
 *  4 - loop modifying multiple far vars wrong
 * 60 - all pass
 */

int test_loops()
{
	int a00, a01, a02, a03, a04, a05, a06, a07;
	int a08, a09, a10, a11, a12, a13, a14, a15;
	int a16, a17, a18, a19, a20, a21, a22, a23;
	int a24, a25, a26, a27, a28, a29, a30, a31;
	int a32, a33, a34, a35, a36, a37, a38, a39;
	int a40, a41, a42, a43, a44, a45, a46, a47;
	int a48, a49, a50, a51, a52, a53, a54, a55;
	int a56, a57, a58, a59, a60, a61, a62, a63;
	int a64, a65, a66, a67, a68, a69, a70, a71;
	int a72, a73, a74, a75, a76, a77, a78, a79;
	int a80, a81, a82, a83, a84, a85, a86, a87;
	int a88, a89, a90, a91, a92, a93, a94, a95;
	int a96, a97, a98, a99;
	int b00, b01, b02, b03, b04, b05, b06, b07;
	int b08, b09, b10, b11, b12, b13, b14, b15;
	/* 116 + 8 + 5 = 129, far zone active */
	int i, j, sum;

	/* simple loop with far counter */
	b15 = 0;
	i = 0;
	while (i < 100) {
		b15 = b15 + 1;
		i = i + 1;
	}
	if (b15 != 100) return 1;

	/* nested loop with far accumulators */
	b14 = 0;
	i = 0;
	while (i < 5) {
		j = 0;
		while (j < 4) {
			b14 = b14 + 1;
			j = j + 1;
		}
		i = i + 1;
	}
	if (b14 != 20) return 2;

	/* while with far condition variable */
	b13 = 50;
	sum = 0;
	while (b13 > 0) {
		sum = sum + 1;
		b13 = b13 - 5;
	}
	if (sum != 10) return 3;

	/* loop modifying two far vars */
	b14 = 0;
	b15 = 1000;
	i = 0;
	while (i < 10) {
		b14 = b14 + 3;
		b15 = b15 - 7;
		i = i + 1;
	}
	if (b14 != 30) return 4;
	if (b15 != 930) return 4;

	return 60;
}

int main()
{
	return test_loops();
}
