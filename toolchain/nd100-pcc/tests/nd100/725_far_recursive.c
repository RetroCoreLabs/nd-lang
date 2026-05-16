/*
 * Test 725: Recursive function with far-zone locals.
 * Each recursion frame has locals in far zone.
 * Tests that spill mechanism works correctly with recursion.
 *
 * Checks:
 *  1 - recursion result wrong
 *  2 - local preservation through recursion wrong
 * 52 - all pass
 */

int far_recurse(n)
	int n;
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
	int saved;
	/* 117 locals + 8 + 5 = 130, spill active */

	saved = n * 10;
	b15 = n + 100;

	if (n <= 0) return 0;

	a00 = far_recurse(n - 1);

	/* verify our frame survived */
	if (b15 != n + 100) return -1;
	if (saved != n * 10) return -2;

	return a00 + n;
}

int main()
{
	int result;

	result = far_recurse(5);
	/* 1+2+3+4+5 = 15 */
	if (result != 15) return 1;

	result = far_recurse(3);
	if (result != 6) return 2;

	return 52;
}
