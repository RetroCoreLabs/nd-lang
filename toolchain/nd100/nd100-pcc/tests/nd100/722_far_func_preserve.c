/*
 * Test 722: Function calls must preserve far-zone locals.
 * Store values in far zone, make multiple function calls with
 * varying arg counts, verify far locals survive.
 *
 * Checks:
 *  1 - far local changed after 1-arg call
 *  2 - far local changed after 3-arg call
 *  3 - far local changed after 8-arg call
 *  4 - far long changed after call
 *  5 - multiple far locals wrong after nested calls
 * 49 - all pass
 */

int sink;
int f1(a) int a; { sink = a; return a + 1; }
int f3(a, b, c) int a, b, c; { sink = a + b + c; return sink; }
int f8(a, b, c, d, e, f, g, h)
	int a, b, c, d, e, f, g, h;
{ sink = a+b+c+d+e+f+g+h; return sink; }

int test_preserve()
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
	long far_long;
	/* 116 ints + 1 long(2) = 118 + 8 + 5 = 131 */

	b14 = 1234;
	b15 = 5678;
	far_long = 99999;

	f1(42);
	if (b14 != 1234) return 1;

	f3(10, 20, 30);
	if (b15 != 5678) return 2;

	f8(1, 2, 3, 4, 5, 6, 7, 8);
	if (b14 != 1234) return 3;
	if (far_long != 99999) return 4;

	/* nested: use far local as arg, verify others unchanged */
	f3(b14, b15, (int)far_long);
	if (b14 != 1234) return 5;

	return 49;
}

int main()
{
	return test_preserve();
}
