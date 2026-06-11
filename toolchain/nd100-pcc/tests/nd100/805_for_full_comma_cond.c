/*
 * Bug #119 regression: full for-loop (init; comma-cond; post) where the
 * controlling expression is a comma operator.  Exercises that the
 * comma's left operand is re-evaluated each iteration AND that the
 * for init and post expressions are not disturbed.
 * main() returns the number of FAILED sub-tests.
 */

int g_counter;

int
nextv()
{
	return g_counter++;	/* 0, 1, 2, 3, ... */
}

/* for (i = 0 ; c = nextv(), c < 3 ; i++) */
int
f1()
{
	int c, n, i;

	g_counter = 0;
	n = 0;
	c = -1;
	for (i = 0; c = nextv(), c < 3; i++) {
		n++;
		if (n > 50)
			break;
	}
	/* c: 0,1,2 run then 3 stops -> n==3, i==3, c==3 */
	if (c == 3 && n == 3 && i == 3)
		return 0;
	return 1;
}

/* comma in BOTH the for-init and the for-condition */
int
f2()
{
	int c, n, i, j;

	g_counter = 0;
	n = 0;
	c = -1;
	for (i = 0, j = 100; c = nextv(), c < 3; i++) {
		n++;
		if (n > 50)
			break;
	}
	if (c == 3 && n == 3 && i == 3 && j == 100)
		return 0;
	return 1;
}

int
main()
{
	int fails;

	fails = 0;
	fails = fails + f1();
	fails = fails + f2();
	return fails;
}
