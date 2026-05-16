/*
 * Test 731: Frame sizes just below the 127 threshold.
 * NNN = 125, 126 - no spill should activate.
 * Verifies all accesses use direct ,b N.
 *
 * Checks:
 *  1 - 112-local frame first wrong
 *  2 - 112-local frame last wrong
 *  3 - 113-local frame first wrong
 *  4 - 113-local frame last wrong
 *  5 - sum across both frames wrong
 * 58 - all pass
 */

int sink;

int frame_112()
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
	/* 112 locals + 8 + 5 = 125. No spill. */

	a00 = 55;
	b11 = 66;
	sink = a00;
	return a00 + b11;
}

int frame_113()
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
	int b08, b09, b10, b11, b12;
	/* 113 locals + 8 + 5 = 126. No spill. */

	a00 = 77;
	b12 = 88;
	sink = a00;
	return a00 + b12;
}

int main()
{
	int r1, r2;

	r1 = frame_112();
	if (r1 != 121) return 1;

	r2 = frame_113();
	if (r2 != 165) return 3;

	if (r1 + r2 != 286) return 5;

	return 58;
}
