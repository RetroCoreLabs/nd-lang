/*
 * Test 736: Address-of far-zone local passed to function.
 * Taking &far_local must produce correct address even though
 * the local is accessed via overflow area indirection.
 *
 * Checks:
 *  1 - write through pointer to far local wrong
 *  2 - far local not updated after indirect write
 *  3 - read through pointer to far local wrong
 *  4 - array in far zone via pointer wrong
 * 63 - all pass
 */

int sink;

void set_val(p, v)
	int *p;
	int v;
{
	*p = v;
}

int get_val(p)
	int *p;
{
	return *p;
}

void fill_arr(p, n)
	int *p;
	int n;
{
	int i;
	i = 0;
	while (i < n) {
		p[i] = (i + 1) * 10;
		i = i + 1;
	}
}

int test_addr()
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
	int farr[5];
	/* 116 + 5 = 121 + 8 + 5 = 134, spill active */

	b15 = 0;
	set_val(&b15, 42);
	if (b15 != 42) return 1;

	b14 = 99;
	set_val(&b14, 77);
	if (b14 != 77) return 2;

	b13 = 123;
	if (get_val(&b13) != 123) return 3;

	fill_arr(farr, 5);
	if (farr[0] != 10) return 4;
	if (farr[4] != 50) return 4;

	return 63;
}

int main()
{
	return test_addr();
}
