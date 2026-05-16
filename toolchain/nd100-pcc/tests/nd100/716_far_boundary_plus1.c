/*
 * Test 716: Frame with 128 words (just triggers spill).
 * 115 user locals + 8 argsz + 5 AUTOINIT = 128 words.
 * NNN=128 > 127, so spill activates. One local in far zone.
 *
 * Checks:
 *  1 - first local (near) wrong
 *  2 - last local (far zone, the 115th) wrong
 *  3 - near local after call wrong
 *  4 - far local after call wrong
 *  5 - addition across zones wrong
 * 43 - all pass
 */

int sink;
int nop(x) int x; { sink = x; return x; }

int test_plus1()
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
	int b08, b09, b10, b11, b12, b13, b14;
	/* 115 locals = 115 + 8 + 5 = 128 -> spill triggers */

	a00 = 111;
	b14 = 222;
	a57 = 333;

	nop(a00);

	if (a00 != 111) return 1;
	if (b14 != 222) return 2;

	nop(b14);

	if (a00 != 111) return 3;
	if (b14 != 222) return 4;
	if (a00 + b14 + a57 != 111 + 222 + 333) return 5;

	return 43;
}

int main()
{
	return test_plus1();
}
