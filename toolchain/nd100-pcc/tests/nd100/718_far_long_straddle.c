/*
 * Test 718: Long (2-word) value straddling the near/far boundary.
 * The MSW might be in near zone and LSW in far zone (or vice versa).
 * This tests STD/LDD behavior at the exact boundary.
 *
 * 114 int locals + 1 long (2 words) = 116 words + 8 + 5 = 129.
 * The long is at offset 115-116 from first local.
 * With spill_near_limit = 119, offset -120 is boundary.
 *
 * Checks:
 *  1 - long store/load failed
 *  2 - long comparison failed
 *  3 - long after function call wrong
 *  4 - long addition failed
 * 45 - all pass
 */

int sink;
int nop(x) int x; { sink = x; return x; }

int test_long_straddle()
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
	long straddle;
	/* 114 ints + 1 long(2) = 116 words + 8 + 5 = 129 */

	a00 = 1;
	straddle = 100000;

	if (straddle != 100000) return 1;
	if (straddle < 99999) return 2;

	nop(a00);

	if (straddle != 100000) return 3;

	straddle = straddle + 5000;
	if (straddle != 105000) return 4;

	return 45;
}

int main()
{
	return test_long_straddle();
}
