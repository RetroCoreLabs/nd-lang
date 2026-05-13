/*
 * Test 699: .comm size for struct with char array member.
 * Regression test for .comm size bug (#112).
 *
 * defzero() computes .comm size via tsize()/SZINT. For structs
 * containing char arrays, tsize() must return the ND-100 size
 * (one word per char, ALCHAR=16), not the PDP-11 packed size
 * (two chars per word). Wrong .comm size causes array element
 * overlap when NMOUNT > 1.
 *
 * This test checks that sizeof and actual struct stride match
 * the expected word count, and that writing to arr[1] fields
 * does not corrupt arr[0].
 *
 * struct blob = marker(1) + name[12](12) + last(1) = 14 words
 *
 * Checks:
 *  1 - sizeof(struct blob) wrong
 *  2 - struct stride wrong (arr[1] starts at wrong offset)
 *  3 - arr[0].last clobbered by arr[1] write
 * 21 - all pass
 */

struct blob {
	int marker;
	char name[12];
	int last;
};

struct blob arr[3];

main()
{
	int stride;
	int *p0, *p1;

	if (sizeof(struct blob) != 28) return 1;

	p0 = (int *)&arr[0];
	p1 = (int *)&arr[1];
	stride = p1 - p0;
	if (stride != 14) return 2;

	arr[0].last = 42;
	arr[1].marker = 77;
	arr[1].last = 88;
	if (arr[0].last != 42) return 3;

	return 21;
}
