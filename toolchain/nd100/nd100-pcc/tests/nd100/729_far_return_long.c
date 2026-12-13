/*
 * Test 729: Function returning long stored to far-zone local.
 * Tests that the 2-word return value lands correctly in far zone.
 *
 * Checks:
 *  1 - long return store wrong
 *  2 - second long return wrong
 *  3 - long return after other call wrong
 *  4 - long return addition wrong
 * 56 - all pass
 */

long make_long(hi, lo)
	int hi, lo;
{
	long result;
	result = hi;
	result = result * 1000;
	result = result + lo;
	return result;
}

int sink;
int nop(x) int x; { sink = x; return x; }

int test_retlong()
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
	int b08, b09, b10, b11;
	long far_l1, far_l2;
	/* 112 + 4 long words = 116 + 8 + 5 = 129 */

	far_l1 = make_long(50, 123);
	if (far_l1 != 50123) return 1;

	far_l2 = make_long(30, 456);
	if (far_l2 != 30456) return 2;

	nop(42);
	if (far_l1 != 50123) return 3;

	far_l1 = far_l1 + far_l2;
	if (far_l1 != 80579) return 4;

	return 56;
}

int main()
{
	return test_retlong();
}
