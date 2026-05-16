/*
 * Test 730: Far-zone locals used as function arguments.
 * The value must be loaded from far zone into arg area.
 *
 * Checks:
 *  1 - single far arg wrong
 *  2 - two far args wrong
 *  3 - mixed near+far args wrong
 *  4 - far local as all 3 args wrong
 *  5 - far local unchanged after being arg
 * 57 - all pass
 */

int sink;
int add2(a, b) int a, b; { return a + b; }
int add3(a, b, c) int a, b, c; { return a + b + c; }

int test_far_arg()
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
	/* 116 locals + 8 + 5 = 129 */
	int result;

	a00 = 10;
	b14 = 20;
	b15 = 30;

	result = add2(b14, 5);
	if (result != 25) return 1;

	result = add2(b14, b15);
	if (result != 50) return 2;

	result = add3(a00, b14, b15);
	if (result != 60) return 3;

	result = add3(b14, b14, b14);
	if (result != 60) return 4;

	if (b14 != 20) return 5;

	return 57;
}

int main()
{
	return test_far_arg();
}
