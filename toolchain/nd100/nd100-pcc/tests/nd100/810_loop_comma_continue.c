/*
 * Bug #119 regression: `continue` inside a loop whose controlling
 * expression is a comma operator.  `continue` is a SEPARATE back-edge
 * to contlab; the comma's left operand must re-evaluate on that path
 * too, not just on the fall-through back-edge.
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
	int c, n, skipped;

	g_counter = 0;
	n = 0;
	skipped = 0;
	while (c = nextv(), c < 6) {
		if (c == 2) {
			skipped++;
			continue;
		}
		n++;
		if (n > 50)
			break;
	}
	/*
	 * c = 0,1,2(continue),3,4,5 run then 6 stops.
	 * n counts 0,1,3,4,5 -> n==5; skipped==1; c==6
	 */
	if (c == 6 && n == 5 && skipped == 1)
		return 0;
	return 1;
}

int
main()
{
	return t1();
}
