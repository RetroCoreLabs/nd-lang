/*
 * Test 717: Frame with 130 words (3 locals in far zone).
 * 117 user locals + 8 argsz + 5 AUTOINIT = 130 words.
 * Tests multiple far-zone accesses in one function.
 *
 * Checks:
 *  1 - near zone first wrong
 *  2 - far zone first wrong
 *  3 - far zone second wrong
 *  4 - far zone third wrong
 *  5 - near/far sum wrong
 *  6 - far/far sum wrong
 * 44 - all pass
 */

int sink;
int nop(x) int x; { sink = x; return x; }

int test_plus3()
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
	int b16;
	/* 117 locals: 117 + 8 + 5 = 130 */

	a00 = 10;
	a50 = 20;
	b14 = 30;
	b15 = 40;
	b16 = 50;

	nop(0);

	if (a00 != 10) return 1;
	if (b14 != 30) return 2;
	if (b15 != 40) return 3;
	if (b16 != 50) return 4;
	if (a00 + b16 != 60) return 5;
	if (b14 + b15 + b16 != 120) return 6;

	return 44;
}

int main()
{
	return test_plus3();
}
