/*
 * Test 720: Mixed near/far operations - add, copy, compare.
 * Near-zone int added to far-zone int, copy both directions.
 *
 * Checks:
 *  1 - near+far add wrong
 *  2 - copy near->far wrong
 *  3 - copy far->near wrong
 *  4 - far*near wrong
 *  5 - conditional on far value wrong
 *  6 - near modified after far op
 * 47 - all pass
 */

int sink;
int nop(x) int x; { sink = x; return x; }

int test_mixed()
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
	/* 116 locals + 8 + 5 = 129 -> spill */
	int near_v, far_v, result;

	near_v = 7;
	far_v = 13;
	a00 = 100;
	b15 = 200;

	/* near + far */
	result = near_v + far_v;
	if (result != 20) return 1;

	/* copy near -> far */
	b15 = near_v;
	if (b15 != 7) return 2;

	/* copy far -> near */
	near_v = b15 + 3;
	if (near_v != 10) return 3;

	/* multiply near*far */
	a00 = 5;
	b15 = 9;
	result = a00 * b15;
	if (result != 45) return 4;

	/* conditional on far value */
	b15 = 100;
	nop(0);
	if (b15 > 50) {
		result = 1;
	} else {
		result = 0;
	}
	if (result != 1) return 5;

	/* verify near not clobbered */
	a00 = 77;
	b15 = a00 + 1;
	nop(b15);
	if (a00 != 77) return 6;

	return 47;
}

int main()
{
	return test_mixed();
}
