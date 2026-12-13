/*
 * Test 715: Frame with EXACTLY 127 words (no spill triggered).
 * AUTOINIT=5, argsz=8, 114 user locals + 8 args + 5 auto = 127.
 * NNN=127, spill_near_limit=119, but actual_NNN<=127 so no spill.
 * All accesses should use direct ,b N addressing.
 *
 * Checks:
 *  1 - first local wrong
 *  2 - last local wrong
 *  3 - mid local wrong
 *  4 - sum check failed
 *  5 - function call clobbered local
 * 42 - all pass
 */

int sink;
int consume(a, b, c, d, e, f, g, h)
	int a, b, c, d, e, f, g, h;
{
	sink = a + b + c + d + e + f + g + h;
	return sink;
}

int test_exact()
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
	/* 114 locals total */

	a00 = 10;
	a50 = 60;
	b13 = 99;
	a99 = 77;

	consume(1, 2, 3, 4, 5, 6, 7, 8);

	if (a00 != 10) return 1;
	if (b13 != 99) return 2;
	if (a50 != 60) return 3;
	if (a00 + a50 + b13 + a99 != 10 + 60 + 99 + 77) return 4;

	consume(a00, a50, b13, a99, 5, 6, 7, 8);
	if (a00 != 10) return 5;

	return 42;
}

int main()
{
	return test_exact();
}
