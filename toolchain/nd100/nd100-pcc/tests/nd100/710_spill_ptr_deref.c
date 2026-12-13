/*
 * Test 710: Pointer parameter dereferenced multiple times
 * with spill active. The pointer itself is at a positive
 * B-offset (parameter), but it points to data that may
 * be on the stack. Multiple dereferences test that the
 * pointer value is consistently read from the stack.
 *
 * Checks:
 *  1 - first deref wrong
 *  2 - second deref wrong (after modifying target)
 *  3 - deref after function call wrong
 *  4 - accumulated deref sum wrong
 * 21 - all pass
 */

int dummy(x)
	int x;
{
	return x;
}

int ptr_test(p, q)
	int *p;
	int *q;
{
	int buf[120];
	int v1, v2, v3;

	buf[0] = 1;
	buf[119] = 2;

	/* first deref */
	v1 = *p;

	/* modify target and deref again */
	*p = v1 + 10;
	v2 = *p;

	/* call to potentially disturb registers */
	dummy(buf[0]);

	/* deref after call */
	v3 = *p + *q;

	if (v1 != 42) return 1;
	if (v2 != 52) return 2;
	if (v3 != 52 + 99) return 3;
	if (v1 + v2 + v3 != 42 + 52 + 151) return 4;

	return 21;
}

main()
{
	int x, y;

	x = 42;
	y = 99;
	return ptr_test(&x, &y);
}
