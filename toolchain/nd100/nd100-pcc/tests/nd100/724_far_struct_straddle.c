/*
 * Test 724: Struct with fields straddling near/far boundary.
 * A struct placed so its first fields are in near zone
 * and later fields are in far zone.
 *
 * Checks:
 *  1 - struct near field wrong
 *  2 - struct far field wrong
 *  3 - struct long field wrong (crosses boundary)
 *  4 - struct after call wrong
 *  5 - struct field arithmetic wrong
 * 51 - all pass
 */

struct big {
	int f0, f1, f2, f3, f4, f5, f6, f7;
	int f8, f9;
	long fl;
};

int sink;
int nop(x) int x; { sink = x; return x; }

int test_struct_straddle()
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
	int b00, b01, b02, b03, b04;
	struct big s;
	/* 105 ints + 12 struct words = 117 + 8 + 5 = 130 */

	s.f0 = 11;
	s.f9 = 99;
	s.fl = 77777;
	a00 = 5;

	if (s.f0 != 11) return 1;
	if (s.f9 != 99) return 2;
	if (s.fl != 77777) return 3;

	nop(a00);

	if (s.f0 != 11) return 4;
	if (s.f0 + s.f9 != 110) return 5;

	return 51;
}

int main()
{
	return test_struct_straddle();
}
