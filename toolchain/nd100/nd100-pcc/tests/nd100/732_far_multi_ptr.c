/*
 * Test 732: Multiple pointer loads from far zone in same expression.
 * Multiple struct pointers stored in far zone, dereferenced together.
 *
 * Checks:
 *  1 - ptr1 deref wrong
 *  2 - ptr2 deref wrong
 *  3 - ptr1->f + ptr2->f expression wrong
 *  4 - ptr swap and deref wrong
 *  5 - triple ptr expression wrong
 * 59 - all pass
 */

struct node {
	int val;
	int next;
};

struct node g1, g2, g3;
int sink;
int nop(x) int x; { sink = x; return x; }

int test_multi_ptr()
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
	int b08, b09;
	struct node *p1, *p2, *p3;
	/* 110 + 3 ptrs = 113 + 8 + 5 = 126... need more */
	int c00, c01, c02;
	/* 116 + 8 + 5 = 129, spill active */
	int result;

	g1.val = 100;
	g2.val = 200;
	g3.val = 300;
	p1 = &g1;
	p2 = &g2;
	p3 = &g3;

	if (p1->val != 100) return 1;
	if (p2->val != 200) return 2;

	result = p1->val + p2->val;
	if (result != 300) return 3;

	/* swap pointers */
	nop(0);
	p1 = &g2;
	p2 = &g1;
	if (p1->val != 200) return 4;

	/* triple expression */
	p1 = &g1;
	p2 = &g2;
	result = p1->val + p2->val + p3->val;
	if (result != 600) return 5;

	return 59;
}

int main()
{
	return test_multi_ptr();
}
