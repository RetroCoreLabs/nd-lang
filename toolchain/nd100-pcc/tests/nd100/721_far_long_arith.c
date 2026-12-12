/*
 * Test 721: Long (2-word) values in far zone - arithmetic.
 * Tests store, load, compare, add, subtract of longs in far zone.
 *
 * Checks:
 *  1 - long store/load in far zone wrong
 *  2 - long compare failed
 *  3 - long add in far zone wrong
 *  4 - long subtract wrong
 *  5 - long after multiple calls wrong
 *  6 - two far longs interaction
 * 48 - all pass
 */

int sink;
int nop(x) int x; { sink = x; return x; }

int test_far_long()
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
	int b08, b09, b10, b11, b12, b13;
	long far1, far2;
	/* 114 ints + 2 longs(4 words) = 118 + 8 + 5 = 131 */

	far1 = 200000;
	far2 = 100000;

	if (far1 != 200000) return 1;
	if (far1 <= far2) return 2;

	far1 = far1 + 50000;
	if (far1 != 250000) return 3;

	far1 = far1 - 150000;
	if (far1 != 100000) return 4;

	nop(1);
	nop(2);
	nop(3);
	if (far2 != 100000) return 5;

	far1 = 30000;
	far2 = 20000;
	far1 = far1 + far2;
	if (far1 != 50000) return 6;

	return 48;
}

int main()
{
	return test_far_long();
}
