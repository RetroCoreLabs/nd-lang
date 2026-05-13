/*
 * Test 686: (int)&struct->char_member returns correct word offset.
 * Regression test for char-struct-offset-address bug.
 *
 * Before the fix, (int)&struct->char_member was linearized as
 * T*2+X (byte address) while (int)&struct returned the word
 * address, causing mixed-unit subtraction to produce garbage.
 *
 * Checks:
 *  1 - flag1 word offset wrong (expected 200)
 *  2 - flag2 word offset wrong (expected 201)
 *  3 - after word offset wrong (expected 202)
 * 21 - all pass
 */

struct big {
	int arr[200];
	char flag1;
	char flag2;
	int after;
};

struct big g;

main()
{
	int off1, off2, off3;
	int base;

	base = (int)&g;
	off1 = (int)&g.flag1 - base;
	off2 = (int)&g.flag2 - base;
	off3 = (int)&g.after - base;

	if (off1 != 200) return 1;
	if (off2 != 201) return 2;
	if (off3 != 202) return 3;

	return 21;
}
