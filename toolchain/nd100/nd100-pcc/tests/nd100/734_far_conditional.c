/*
 * Test 734: Conditional branches based on far-zone values.
 * Tests that comparisons with far-zone operands generate
 * correct code (the load-from-ovf + compare sequence).
 *
 * Checks:
 *  1 - if/else on far value wrong
 *  2 - switch-like cascade on far wrong
 *  3 - compound condition (far && near) wrong
 *  4 - far > far comparison wrong
 *  5 - far == constant wrong
 * 61 - all pass
 */

int sink;
int nop(x) int x; { sink = x; return x; }

int test_cond()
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
	/* 116 + 8 + 5 = 129 */
	int result;

	/* if/else on far value */
	b15 = 42;
	if (b15 > 40) {
		result = 1;
	} else {
		result = 0;
	}
	if (result != 1) return 1;

	/* cascade */
	b14 = 3;
	nop(0);
	if (b14 == 1) {
		result = 10;
	} else if (b14 == 2) {
		result = 20;
	} else if (b14 == 3) {
		result = 30;
	} else {
		result = 0;
	}
	if (result != 30) return 2;

	/* compound condition */
	a00 = 5;
	b13 = 10;
	if (a00 > 0 && b13 > 5) {
		result = 1;
	} else {
		result = 0;
	}
	if (result != 1) return 3;

	/* far > far */
	b14 = 100;
	b15 = 50;
	if (b14 > b15) {
		result = 1;
	} else {
		result = 0;
	}
	if (result != 1) return 4;

	/* far == constant */
	b12 = 777;
	nop(0);
	if (b12 == 777) {
		result = 1;
	} else {
		result = 0;
	}
	if (result != 1) return 5;

	return 61;
}

int main()
{
	return test_cond();
}
