/*
 * Bug #119 regression: comma operator in a do-while controlling
 * expression.  The do-while condition is at the bottom of the loop,
 * but the comma's left operand must still be evaluated on every
 * iteration.  main() returns the number of FAILED sub-tests.
 */

int g_counter;

int
nextv()
{
	return g_counter++;	/* 0, 1, 2, 3, ... */
}

/* do { ... } while (c = nextv(), c < 3) */
int
d1()
{
	int c, n;

	g_counter = 0;
	n = 0;
	c = -1;
	do {
		n++;
		if (n > 50)
			break;
	} while (c = nextv(), c < 3);
	/* iterations: c=0(go),1(go),2(go),3(stop) -> n==4, c==3 */
	if (c == 3 && n == 4)
		return 0;
	return 1;
}

int
main()
{
	return d1();
}
