/*
 * Bug: while (c = f(), cond) hoists the comma's left operand (c = f())
 * out of the loop, so it runs once in the preheader and the back-edge
 * only re-tests the right operand.  The whole controlling expression
 * (including the comma's left side and its side effects) must be
 * re-evaluated every iteration.
 *
 * Pure int / function reproducer (no char*, no target-specific types).
 * main() returns the number of FAILED sub-tests, so exit code 0 == all pass.
 */

int g_counter;

int
nextv()
{
	return g_counter++;	/* 0, 1, 2, 3, ... */
}

int
istrue(c)
	int c;
{
	return c < 3;
}

/* while (c = nextv(), c < 3) -- comma with inline relational RHS */
int
v1()
{
	int c, n;

	g_counter = 0;
	n = 0;
	c = -1;
	while (c = nextv(), c < 3) {
		n++;
		if (n > 50)
			break;
	}
	/* expect c == 3 (the value that stopped the loop) and n == 3 */
	if (c == 3 && n == 3)
		return 0;
	return 1;
}

/* while (c = nextv(), istrue(c)) -- comma with function-call RHS */
int
v2()
{
	int c, n;

	g_counter = 0;
	n = 0;
	c = -1;
	while (c = nextv(), istrue(c)) {
		n++;
		if (n > 50)
			break;
	}
	if (c == 3 && n == 3)
		return 0;
	return 1;
}

/* for (; c = nextv(), c < 3 ; ) -- same comma in a for condition */
int
v3()
{
	int c, n;

	g_counter = 0;
	n = 0;
	c = -1;
	for (; c = nextv(), c < 3 ;) {
		n++;
		if (n > 50)
			break;
	}
	if (c == 3 && n == 3)
		return 0;
	return 1;
}

/* while ((c = nextv()) >= 0 && c < 3) -- assignment inside && (control case) */
int
v4()
{
	int c, n;

	g_counter = 0;
	n = 0;
	c = -1;
	while ((c = nextv()) >= 0 && c < 3) {
		n++;
		if (n > 50)
			break;
	}
	if (c == 3 && n == 3)
		return 0;
	return 1;
}

int
main()
{
	int fails;

	fails = 0;
	fails = fails + v1();
	fails = fails + v2();
	fails = fails + v3();
	fails = fails + v4();
	return fails;
}
