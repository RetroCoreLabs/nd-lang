/*
 * Test 735: Large argsz shifts spill_near_limit down.
 * Function calls with 12 args => argsz=12.
 * spill_near_limit = 127 - 12 = 115.
 * Frame: 108 locals + 12 + 5 = 125 (just under 127, no spill).
 * Then: 109 locals + 12 + 5 = 126 (still no spill).
 * Then: 110 locals + 12 + 5 = 127 (boundary, no spill).
 * Then: 111 locals + 12 + 5 = 128 (spill triggers!).
 *
 * This tests that large argsz correctly adjusts the boundary.
 *
 * Checks:
 *  1 - near-limit local wrong with 12-arg call
 *  2 - far local wrong after 12-arg call
 *  3 - 12-arg call return value wrong
 *  4 - far local survives 12-arg call
 * 62 - all pass
 */

int sink;
int sum12(a, b, c, d, e, f, g, h, i, j, k, l)
	int a, b, c, d, e, f, g, h, i, j, k, l;
{
	sink = a+b+c+d+e+f+g+h+i+j+k+l;
	return sink;
}

int test_large_args()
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
	int b08, b09, b10;
	/* 111 locals + max(12,8) argsz=12 + 5 = 128 -> spill! */
	int result;

	a00 = 11;
	b10 = 22;

	result = sum12(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);
	/* sum = 78 */

	if (a00 != 11) return 1;
	if (b10 != 22) return 2;
	if (result != 78) return 3;

	b10 = 999;
	result = sum12(10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120);
	if (b10 != 999) return 4;

	return 62;
}

int main()
{
	return test_large_args();
}
