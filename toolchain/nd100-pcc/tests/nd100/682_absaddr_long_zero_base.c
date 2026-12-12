/* Bug #108 regression: long at base address 0 (null page).
 * Edge case: if base=0, the correct address for member at
 * offset N is just N. With the old bug, addr>>16 would also
 * be 0, making the bug invisible for base=0.
 * This test ensures the code path is correct for all bases.
 */

struct zerobase {
	int pad[10];
	long val;
	int end;
};

#define z (*(struct zerobase *)0)

struct onebase {
	int pad[10];
	long val;
};

#define o (*(struct onebase *)1)

int
test_zero_base()
{
	z.val = 42;
	z.end = 99;
	return 0;
}

int
test_one_base()
{
	o.val = 84;
	return 0;
}

main()
{
	return 0;
}
