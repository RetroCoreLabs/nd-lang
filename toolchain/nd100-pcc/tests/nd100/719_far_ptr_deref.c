/*
 * Test 719: Pointer stored in far zone, then dereferenced.
 * This is the kernel regression pattern (namei-like).
 * Pointer in far local, deref for int/long fields after call.
 *
 * Checks:
 *  1 - ptr deref int field wrong
 *  2 - ptr deref second field wrong
 *  3 - ptr deref after call wrong
 *  4 - ptr deref long field wrong
 *  5 - multiple ptr loads same expression
 * 46 - all pass
 */

struct data {
	int x;
	int y;
	long z;
};

struct data gd;
int sink;
int clobber(a, b, c) int a, b, c; { sink = a + b + c; return a; }

int test_ptr_far()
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
	struct data *dp;
	/* 114 ints + 1 ptr = 115 + 8 + 5 = 128 -> spill */

	gd.x = 42;
	gd.y = 99;
	gd.z = 50000;
	dp = &gd;

	if (dp->x != 42) return 1;
	if (dp->y != 99) return 2;

	clobber(1, 2, 3);

	if (dp->x != 42) return 3;
	if (dp->z != 50000) return 4;
	if (dp->x + dp->y != 141) return 5;

	return 46;
}

int main()
{
	return test_ptr_far();
}
