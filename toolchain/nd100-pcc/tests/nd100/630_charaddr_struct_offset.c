/* XFAIL: (int)&struct->char_member - (int)&struct mixes units */
/* (int)wordptr returns word addr, (int)charptr returns byte addr. */
/* Subtracting the two mixes address spaces = garbage. */
/* NOT FIXABLE without breaking (int)wordptr semantics. */
/* Workaround: cast both to (char*) first, or use offsetof(). */

struct big {
	int arr[200];
	char flag1;
	int after;
};

struct big g;

main()
{
	int off_flag1, off_after, base;

	base = (int)&g;
	off_flag1 = (int)&g.flag1 - base;
	off_after = (int)&g.after - base;

	/* off_after is word offset (correct, both word ptrs) */
	if (off_after != 201)
		return 1;

	/* off_flag1 is byte addr - word addr = GARBAGE */
	/* This is a known limitation: (int)charptr and */
	/* (int)wordptr return different address spaces. */
	if (off_flag1 != 200)
		return 2;

	return 0;
}
