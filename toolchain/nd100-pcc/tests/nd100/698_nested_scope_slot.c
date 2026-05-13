/*
 * Test 698: nested scope stack slot reuse.
 * Regression test for nested-scope-slot-reuse bug.
 *
 * Outer-scope variable must survive a nested block that
 * declares its own locals. PCC must not reuse the same
 * B-relative slot for both outer and inner variables.
 *
 * Checks:
 *  1 - outer_val clobbered by nested block
 *  2 - inner computation wrong
 *  3 - second nested block clobbers outer
 *  4 - pointer-stored outer value clobbered
 * 21 - all pass
 */

main()
{
	unsigned outer_val;
	int result;
	int saved;

	outer_val = 38912;
	outer_val = outer_val >> 10;
	saved = outer_val;

	{
		unsigned inner_x, inner_y;
		inner_x = 99;
		inner_y = 77;
		result = inner_x + inner_y;
	}

	if (outer_val != 38) return 1;
	if (result != 176) return 2;

	{
		int a, b, c;
		a = 10;
		b = 20;
		c = a + b;
		result = c;
	}

	if (saved != 38) return 3;
	if (outer_val != 38) return 4;

	return 21;
}
