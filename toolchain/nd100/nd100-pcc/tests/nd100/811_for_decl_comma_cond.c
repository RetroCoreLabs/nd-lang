/*
 * Bug #119 regression: the for-loop DECLARATION variant
 * (for (decl; comma-cond; post)).  This is a distinct grammar rule
 * from the plain for-loop and was the second code path touched by the
 * Bug #119 fix, so it gets its own test.
 * main() returns the number of FAILED sub-tests.
 */

int g_counter;

int
nextv()
{
	return g_counter++;	/* 0, 1, 2, 3, ... */
}

int
t1()
{
	int n;

	g_counter = 0;
	n = 0;
	for (int c; c = nextv(), c < 3;) {
		n++;
		if (n > 50)
			break;
	}
	/* c: 0,1,2 run then 3 stops -> n==3 */
	if (n == 3)
		return 0;
	return 1;
}

int
main()
{
	return t1();
}
