/*
 * Test 708: Struct locals straddling the near/far boundary.
 * A struct that starts in the near zone but extends into
 * the far zone tests that member accesses on both sides
 * of the boundary use the correct addressing mode.
 *
 * With many locals to push the struct across the boundary,
 * early members use direct ,b and later members use _ovf.
 *
 * Checks:
 *  1 - struct field in near zone wrong
 *  2 - struct field in far zone wrong
 *  3 - struct array element wrong
 *  4 - struct sum wrong
 * 21 - all pass
 */

struct big {
	int x;
	int y;
	int z;
	int arr[10];
};

int dummy(x)
	int x;
{
	return x;
}

int straddle_test()
{
	int pad[110];
	struct big s;
	int r;

	/* s starts after pad[110], near the boundary */
	s.x = 11;
	s.y = 22;
	s.z = 33;
	s.arr[0] = 44;
	s.arr[9] = 55;

	pad[0] = 1;
	pad[109] = 2;

	dummy(pad[0]);

	r = s.x + s.y + s.z + s.arr[0] + s.arr[9];
	/* r = 11 + 22 + 33 + 44 + 55 = 165 */

	if (s.x != 11) return 1;
	if (s.arr[9] != 55) return 2;
	if (s.arr[0] != 44) return 3;
	if (r != 165) return 4;

	return 21;
}

main()
{
	return straddle_test();
}
